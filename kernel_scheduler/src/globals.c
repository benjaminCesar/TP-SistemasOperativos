#include "../include/globals.h"
#include "../include/planificacion_mediano.h"

#include <stdlib.h>
#include <time.h>
#include <unistd.h>

t_ks_config config_ks;
t_log* logger = NULL;
t_config* config = NULL;
int km_cliente = -1;
int fd_escucha = -1;
char* path_proceso_inicial = NULL;

t_dictionary* dic_planif_procesos = NULL;
t_list* lista_cpus_ks = NULL;
t_list* lista_ios_ks = NULL;
t_list* lista_mutexes_ks = NULL;
uint32_t next_pid = 0;
atomic_bool scheduler_activo = true;
atomic_bool compactacion_en_curso = false;

pthread_mutex_t mutex_planificacion = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_km = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_km_envio = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_cpus_desalojadas = PTHREAD_COND_INITIALIZER;
pthread_cond_t cond_estado_mediano = PTHREAD_COND_INITIALIZER;

t_list* obtener_cola_sin_lock(t_estado_proceso estado) {
    if (dic_planif_procesos == NULL) return NULL;
    return dictionary_get(dic_planif_procesos, estado_a_string(estado));
}

int posicion_de_proceso_sin_lock(t_list* procesos, t_process* proceso) {
    if (procesos == NULL || proceso == NULL) return -1;
    for (int i = 0; i < list_size(procesos); i++) {
        if (list_get(procesos, i) == proceso) return i;
    }
    return -1;
}

uint64_t tiempo_monotonico_ms(void) {
    struct timespec ahora;
    clock_gettime(CLOCK_MONOTONIC, &ahora);
    return (uint64_t) ahora.tv_sec * 1000ULL + (uint64_t) ahora.tv_nsec / 1000000ULL;
}

void init_planificacion(void) {
    pthread_mutex_lock(&mutex_planificacion);

    if (dic_planif_procesos != NULL) {
        pthread_mutex_unlock(&mutex_planificacion);
        return;
    }

    dic_planif_procesos = dictionary_create();
    dictionary_put(dic_planif_procesos, estado_a_string(NEW), list_create());
    dictionary_put(dic_planif_procesos, estado_a_string(READY), list_create());
    dictionary_put(dic_planif_procesos, estado_a_string(READY_SUSP), list_create());
    dictionary_put(dic_planif_procesos, estado_a_string(EXEC), list_create());
    dictionary_put(dic_planif_procesos, estado_a_string(BLOCK), list_create());
    dictionary_put(dic_planif_procesos, estado_a_string(BLOCK_SUSP), list_create());
    dictionary_put(dic_planif_procesos, estado_a_string(PROC_EXIT), list_create());

    lista_cpus_ks = list_create();
    lista_ios_ks = list_create();
    lista_mutexes_ks = list_create();
    next_pid = 0;

    pthread_mutex_unlock(&mutex_planificacion);
    log_debug(logger, "Planificación inicializada con los 7 estados");
}

void destruir_proceso(void* proceso_ptr) {
    t_process* proceso = proceso_ptr;
    if (proceso == NULL) return;
    free(proceso->path);
    free(proceso->stdin_datos_pendientes);
    free(proceso->stdout_datos_pendientes);
    free(proceso);
}

void destruir_cpu(void* cpu_ptr) {
    t_cpu_ks* cpu = cpu_ptr;
    if (cpu == NULL) return;
    pthread_mutex_destroy(&cpu->mutex_envio);
    free(cpu);
}

void destruir_io(void* io_ptr) {
    t_io_ks* interfaz = io_ptr;
    if (interfaz == NULL) return;
    pthread_mutex_destroy(&interfaz->mutex_envio);
    free(interfaz);
}

void destruir_mutex(void* mutex_ptr) {
    t_mutex_ks* mutex = mutex_ptr;
    if (mutex == NULL) return;
    free(mutex->nombre);
    list_destroy(mutex->cola_espera);
    free(mutex);
}

void destruir_planificacion(void) {
    pthread_mutex_lock(&mutex_planificacion);

    if (lista_mutexes_ks != NULL) {
        list_destroy_and_destroy_elements(lista_mutexes_ks, destruir_mutex);
        lista_mutexes_ks = NULL;
    }

    if (dic_planif_procesos != NULL) {
        /* Cada proceso pertenece a una sola cola, por lo que destruir cada
         * lista con sus elementos no duplica liberaciones. */
        for (int estado = NEW; estado <= PROC_EXIT; estado++) {
            t_list* cola = obtener_cola_sin_lock((t_estado_proceso) estado);
            if (cola != NULL) list_destroy_and_destroy_elements(cola, destruir_proceso);
        }
        dictionary_destroy(dic_planif_procesos);
        dic_planif_procesos = NULL;
    }

    if (lista_cpus_ks != NULL) {
        list_destroy_and_destroy_elements(lista_cpus_ks, destruir_cpu);
        lista_cpus_ks = NULL;
    }

    if (lista_ios_ks != NULL) {
        list_destroy_and_destroy_elements(lista_ios_ks, destruir_io);
        lista_ios_ks = NULL;
    }

    pthread_mutex_unlock(&mutex_planificacion);
}

void encolar(t_estado_proceso estado, t_process* proceso) {
    if (proceso == NULL) return;

    pthread_mutex_lock(&mutex_planificacion);
    t_list* cola = obtener_cola_sin_lock(estado);
    proceso->estado = estado;
    proceso->index = list_add(cola, proceso);
    pthread_mutex_unlock(&mutex_planificacion);
}

bool desencolar(t_estado_proceso estado, t_process* proceso) {
    bool removido = false;

    pthread_mutex_lock(&mutex_planificacion);
    t_list* cola = obtener_cola_sin_lock(estado);
    int posicion = posicion_de_proceso_sin_lock(cola, proceso);
    if (posicion >= 0) {
        list_remove(cola, posicion);
        proceso->index = -1;
        removido = true;
    }
    pthread_mutex_unlock(&mutex_planificacion);

    return removido;
}

bool mover_proceso_sin_lock(t_process* proceso, t_estado_proceso destino,
                            t_estado_proceso* origen_out) {
    if (proceso == NULL) return false;

    t_estado_proceso origen = proceso->estado;
    t_list* cola_origen = obtener_cola_sin_lock(origen);
    t_list* cola_destino = obtener_cola_sin_lock(destino);
    int posicion = posicion_de_proceso_sin_lock(cola_origen, proceso);

    if (posicion < 0 || cola_destino == NULL) return false;

    list_remove(cola_origen, posicion);
    proceso->estado = destino;
    proceso->index = list_add(cola_destino, proceso);
    if (origen_out != NULL) *origen_out = origen;
    return true;
}

bool mover_proceso(t_process* proceso, t_estado_proceso destino) {
    if (proceso == NULL) return false;

    t_estado_proceso origen = proceso->estado;
    pthread_mutex_lock(&mutex_planificacion);
    bool movido = mover_proceso_sin_lock(proceso, destino, &origen);
    pthread_mutex_unlock(&mutex_planificacion);

    if (movido) {
        log_info(logger, "## (%u) Pasa del estado %s al estado %s",
                 proceso->pid, estado_a_string(origen), estado_a_string(destino));
    }
    return movido;
}

t_process* obtener_por_pid(t_estado_proceso estado, uint32_t pid_buscado) {
    t_process* encontrado = NULL;

    pthread_mutex_lock(&mutex_planificacion);
    t_list* procesos = obtener_cola_sin_lock(estado);
    if (procesos != NULL) {
        for (int i = 0; i < list_size(procesos); i++) {
            t_process* proceso = list_get(procesos, i);
            if (proceso->pid == pid_buscado) {
                encontrado = proceso;
                break;
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);

    return encontrado;
}

t_process* buscar_proceso_global(uint32_t pid_buscado) {
    t_process* encontrado = NULL;

    pthread_mutex_lock(&mutex_planificacion);
    for (int estado = NEW; estado <= PROC_EXIT && encontrado == NULL; estado++) {
        t_list* procesos = obtener_cola_sin_lock((t_estado_proceso) estado);
        if (procesos == NULL) continue;
        for (int i = 0; i < list_size(procesos); i++) {
            t_process* proceso = list_get(procesos, i);
            if (proceso->pid == pid_buscado) {
                encontrado = proceso;
                break;
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);

    return encontrado;
}

int obtener_mayor_pid(t_estado_proceso estado) {
    int mayor = -1;

    pthread_mutex_lock(&mutex_planificacion);
    t_list* procesos = obtener_cola_sin_lock(estado);
    if (procesos != NULL) {
        for (int i = 0; i < list_size(procesos); i++) {
            t_process* proceso = list_get(procesos, i);
            if ((int) proceso->pid > mayor) mayor = (int) proceso->pid;
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);

    return mayor;
}

int obtener_mayor_pid_todos_procesos(void) {
    int mayor = -1;
    for (int estado = NEW; estado <= PROC_EXIT; estado++) {
        int candidato = obtener_mayor_pid((t_estado_proceso) estado);
        if (candidato > mayor) mayor = candidato;
    }
    return mayor;
}

t_process* obtener_mayor_prioridad(t_estado_proceso estado) {
    t_process* mas_prioritario = NULL;

    pthread_mutex_lock(&mutex_planificacion);
    t_list* procesos = obtener_cola_sin_lock(estado);
    if (procesos != NULL) {
        for (int i = 0; i < list_size(procesos); i++) {
            t_process* proceso = list_get(procesos, i);
            if (mas_prioritario == NULL ||
                proceso->prioridad_actual < mas_prioritario->prioridad_actual) {
                mas_prioritario = proceso;
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);

    return mas_prioritario;
}

int cantidad_colas_multinivel(void) {
    int cantidad = 0;
    if (config_ks.queues_algorithms == NULL) return 0;
    while (config_ks.queues_algorithms[cantidad] != NULL) cantidad++;
    return cantidad;
}

t_cpu_ks* buscar_cpu_por_fd(int fd) {
    t_cpu_ks* encontrado = NULL;
    pthread_mutex_lock(&mutex_planificacion);
    if (lista_cpus_ks != NULL) {
        for (int i = 0; i < list_size(lista_cpus_ks); i++) {
            t_cpu_ks* cpu = list_get(lista_cpus_ks, i);
            if (cpu->fd == fd) {
                encontrado = cpu;
                break;
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);
    return encontrado;
}

t_cpu_ks* buscar_cpu_por_id(int id) {
    t_cpu_ks* encontrado = NULL;
    pthread_mutex_lock(&mutex_planificacion);
    if (lista_cpus_ks != NULL) {
        for (int i = 0; i < list_size(lista_cpus_ks); i++) {
            t_cpu_ks* cpu = list_get(lista_cpus_ks, i);
            if (cpu->id == id && cpu->conectado) {
                encontrado = cpu;
                break;
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);
    return encontrado;
}

t_cpu_ks* buscar_cpu_por_pid(uint32_t pid) {
    t_cpu_ks* encontrado = NULL;
    pthread_mutex_lock(&mutex_planificacion);
    if (lista_cpus_ks != NULL) {
        for (int i = 0; i < list_size(lista_cpus_ks); i++) {
            t_cpu_ks* cpu = list_get(lista_cpus_ks, i);
            if (cpu->conectado && cpu->ocupado && cpu->pid_ejecutando == pid) {
                encontrado = cpu;
                break;
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);
    return encontrado;
}

t_io_ks* buscar_io_por_tipo(t_tipo_interfaz_io tipo) {
    t_io_ks* encontrada = NULL;

    pthread_mutex_lock(&mutex_planificacion);
    if (lista_ios_ks != NULL) {
        for (int i = 0; i < list_size(lista_ios_ks); i++) {
            t_io_ks* interfaz = list_get(lista_ios_ks, i);
            if (interfaz->tipo == tipo && interfaz->conectado) {
                encontrada = interfaz;
                break;
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);

    return encontrada;
}

char* estado_a_string(t_estado_proceso estado) {
    switch (estado) {
        case NEW:        return "NEW";
        case READY:      return "READY";
        case READY_SUSP: return "SUSP. READY";
        case EXEC:       return "EXEC";
        case BLOCK:      return "BLOCK";
        case BLOCK_SUSP: return "SUSP. BLOCK";
        case PROC_EXIT:  return "EXIT";
        default:         return "DESCONOCIDO";
    }
}

void finalizar_por_corrupcion(void) {
    bool ya_finalizado = false;

    pthread_mutex_lock(&mutex_planificacion);
    if (!scheduler_activo) ya_finalizado = true;
    scheduler_activo = false;
    pthread_cond_broadcast(&cond_cpus_desalojadas);
    pthread_cond_broadcast(&cond_estado_mediano);
    pthread_mutex_unlock(&mutex_planificacion);

    if (ya_finalizado) return;

    log_error(logger, "## Memoria corrupta. Finalizando procesos por Blue Screen of Death (BSOD)");

    pthread_mutex_lock(&mutex_planificacion);
    for (int estado = NEW; estado < PROC_EXIT; estado++) {
        t_list* origen = obtener_cola_sin_lock((t_estado_proceso) estado);
        t_list* destino = obtener_cola_sin_lock(PROC_EXIT);
        while (origen != NULL && list_size(origen) > 0) {
            t_process* proceso = list_remove(origen, 0);
            proceso->estado = PROC_EXIT;
            proceso->cpu_id = -1;
            proceso->finalizando = true;
            proceso->index = list_add(destino, proceso);
            log_info(logger,
                     "## (%u) finalizó su ejecución con motivo de Blue Screen of Death (BSOD)",
                     proceso->pid);
        }
    }

    for (int i = 0; lista_cpus_ks != NULL && i < list_size(lista_cpus_ks); i++) {
        t_cpu_ks* cpu = list_get(lista_cpus_ks, i);
        if (cpu->conectado && cpu->fd >= 0) shutdown(cpu->fd, SHUT_RDWR);
    }
    for (int i = 0; lista_ios_ks != NULL && i < list_size(lista_ios_ks); i++) {
        t_io_ks* io = list_get(lista_ios_ks, i);
        if (io->conectado && io->fd >= 0) shutdown(io->fd, SHUT_RDWR);
    }
    pthread_mutex_unlock(&mutex_planificacion);

    if (fd_escucha >= 0) shutdown(fd_escucha, SHUT_RDWR);
    solicitar_planificacion_mediano();
}
