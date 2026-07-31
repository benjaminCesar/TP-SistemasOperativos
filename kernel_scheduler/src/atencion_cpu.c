#include "../include/atencion_cpu.h"
#include "../include/comunicacion_km.h"
#include "../include/atencion_io.h"
#include "../include/planificacion_mediano.h"
#include "../include/mutexes.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    t_cpu_ks* cpu;
    uint32_t pid;
    uint64_t dispatch_id;
    uint32_t quantum_ms;
} t_quantum_args;

static pthread_mutex_t mutex_temporizadores = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond_temporizadores = PTHREAD_COND_INITIALIZER;
static int temporizadores_activos = 0;
static bool detener_temporizadores = false;

static t_cpu_ks* registrar_cpu(int fd_cpu);
static void desconectar_cpu(t_cpu_ks* cpu, int fd_atendido);
static void procesar_syscall(t_cpu_ks* cpu, t_instruccion* syscall);
static void procesar_retorno_interrupcion(t_cpu_ks* cpu, t_interrupcion* interrupcion);
static void liberar_cpu(t_cpu_ks* cpu, uint32_t pid);
static bool enviar_pid_cpu_con_mutex_tomado(t_cpu_ks* cpu, uint32_t pid);
static bool enviar_interrupcion_cpu(t_cpu_ks* cpu, uint32_t pid,
                                    t_codigo_interrupcion codigo, const char* motivo,
                                    bool* aplicada_out);
static void* controlar_quantum(void* args_ptr);
static void iniciar_quantum_si_corresponde(t_cpu_ks* cpu, t_process* proceso,
                                            uint64_t dispatch_id);
static bool continuar_en_misma_cpu(t_cpu_ks* cpu, t_process* proceso);
static uint32_t siguiente_pid(void);
static bool prioridad_valida(uint32_t prioridad);
static void reencolar_para_continuar(t_process* proceso);
static bool mover_a_ready_al_inicio(t_process* proceso);

static t_list* cola_locked(t_estado_proceso estado) {
    return dictionary_get(dic_planif_procesos, estado_a_string(estado));
}

static int posicion_proceso_locked(t_list* cola, t_process* proceso) {
    for (int i = 0; cola != NULL && i < list_size(cola); i++) {
        if (list_get(cola, i) == proceso) return i;
    }
    return -1;
}

static t_cpu_ks* cpu_libre_locked(void) {
    for (int i = 0; lista_cpus_ks != NULL && i < list_size(lista_cpus_ks); i++) {
        t_cpu_ks* cpu = list_get(lista_cpus_ks, i);
        if (cpu->conectado && !cpu->ocupado) return cpu;
    }
    return NULL;
}

static t_process* proceso_ready_segun_algoritmo_locked(int* posicion_out) {
    t_list* ready = cola_locked(READY);
    if (ready == NULL || list_size(ready) == 0) return NULL;

    if (!string_equals_ignore_case(config_ks.planification_algorithm, "CMN")) {
        *posicion_out = 0;
        return list_get(ready, 0);
    }

    t_process* elegido = NULL;
    int posicion = -1;
    int cantidad_colas = cantidad_colas_multinivel();

    for (int i = 0; i < list_size(ready); i++) {
        t_process* proceso = list_get(ready, i);
        if (proceso->prioridad_actual >= (uint32_t) cantidad_colas) continue;

        /* La lista conserva el orden FIFO. Solo reemplazamos al elegido si
         * encontramos una prioridad estrictamente mayor (número menor). */
        if (elegido == NULL || proceso->prioridad_actual < elegido->prioridad_actual) {
            elegido = proceso;
            posicion = i;
        }
    }

    *posicion_out = posicion;
    return elegido;
}

static bool usa_quantum(t_process* proceso) {
    if (string_equals_ignore_case(config_ks.planification_algorithm, "RR")) return true;
    if (!string_equals_ignore_case(config_ks.planification_algorithm, "CMN")) return false;

    int cantidad = cantidad_colas_multinivel();
    if (proceso->prioridad_actual >= (uint32_t) cantidad) return false;
    return string_equals_ignore_case(config_ks.queues_algorithms[proceso->prioridad_actual], "RR");
}

void atender_cpu(int fd_cpu) {
    uint8_t respuesta = 1;
    if (send(fd_cpu, &respuesta, sizeof(uint8_t), 0) <= 0) return;

    t_cpu_ks* cpu = registrar_cpu(fd_cpu);
    if (cpu == NULL) return;

    planificarCortoPlazo();

    while (scheduler_activo) {
        t_paquete* paquete = paquete_recv(fd_cpu);
        if (paquete == NULL) break;

        pthread_mutex_lock(&mutex_planificacion);
        bool conexion_vigente = cpu->conectado && cpu->fd == fd_cpu;
        pthread_mutex_unlock(&mutex_planificacion);
        if (!conexion_vigente) {
            paquete_destroy(paquete);
            break;
        }

        switch (paquete->codigo_operacion) {
            case SYSCALL: {
                t_instruccion* syscall = instruccion_deserializar(paquete->buffer);
                procesar_syscall(cpu, syscall);
                instruccion_destroy(syscall);
                break;
            }

            case INTERRUPCION: {
                t_interrupcion* interrupcion = interrupcion_deserializar(paquete->buffer);
                procesar_retorno_interrupcion(cpu, interrupcion);
                interrupcion_destroy(interrupcion);
                break;
            }

            default:
                log_warning(logger, "CPU %d envió una operación desconocida: %d",
                            cpu->id, paquete->codigo_operacion);
                break;
        }

        paquete_destroy(paquete);
        planificarCortoPlazo();
    }

    desconectar_cpu(cpu, fd_cpu);
    planificarCortoPlazo();
}

static t_cpu_ks* registrar_cpu(int fd_cpu) {
    t_paquete* registro = paquete_recv(fd_cpu);
    if (registro == NULL) return NULL;

    if (registro->codigo_operacion != REGISTRAR_CPU ||
        registro->buffer->size < sizeof(uint32_t)) {
        log_error(logger, "La CPU conectada no envió REGISTRAR_CPU");
        paquete_destroy(registro);
        return NULL;
    }

    int cpu_id = (int) buffer_read_uint32(registro->buffer);
    paquete_destroy(registro);

    pthread_mutex_lock(&mutex_planificacion);

    /* Si una CPU con el mismo ID se reconecta, se reutiliza la entrada. */
    t_cpu_ks* cpu = NULL;
    for (int i = 0; i < list_size(lista_cpus_ks); i++) {
        t_cpu_ks* candidata = list_get(lista_cpus_ks, i);
        if (candidata->id == cpu_id) {
            cpu = candidata;
            break;
        }
    }

    if (cpu == NULL) {
        cpu = calloc(1, sizeof(t_cpu_ks));
        cpu->id = cpu_id;
        pthread_mutex_init(&cpu->mutex_envio, NULL);
        list_add(lista_cpus_ks, cpu);
    }

    /* El fd y los envíos se reemplazan bajo el mismo mutex utilizado por
     * dispatch e interrupciones. Así nunca se redirige a la conexión nueva
     * un paquete que pertenecía a la anterior. */
    pthread_mutex_lock(&cpu->mutex_envio);

    int fd_anterior = cpu->conectado ? cpu->fd : -1;
    t_process* proceso_recuperado = NULL;

    /* Si se reemplaza una conexión que todavía ejecutaba un proceso, el hilo
     * viejo ya no podrá efectuar su desconexión normal porque el fd cambió.
     * Recuperamos el PID aquí para no dejarlo eternamente en EXEC. */
    if (cpu->conectado && cpu->ocupado) {
        t_list* exec = cola_locked(EXEC);
        for (int i = 0; exec != NULL && i < list_size(exec); i++) {
            t_process* candidato = list_get(exec, i);
            if (candidato->pid != cpu->pid_ejecutando) continue;
            proceso_recuperado = candidato;
            list_remove(exec, i);
            candidato->estado = READY;
            candidato->cpu_id = -1;
            if (compactacion_en_curso) {
                list_add_in_index(cola_locked(READY), 0, candidato);
                candidato->index = 0;
            } else {
                candidato->index = list_add(cola_locked(READY), candidato);
            }
            break;
        }
    }

    cpu->fd = fd_cpu;
    cpu->conectado = true;
    cpu->ocupado = false;
    cpu->desalojo_pendiente = false;
    cpu->pid_ejecutando = 0;
    cpu->dispatch_id++;
    pthread_cond_broadcast(&cond_cpus_desalojadas);

    pthread_mutex_unlock(&cpu->mutex_envio);
    pthread_mutex_unlock(&mutex_planificacion);

    /* Una reconexión con el mismo identificador reemplaza a la conexión
     * anterior. El hilo viejo verificará el fd antes de tocar el estado. */
    if (fd_anterior >= 0 && fd_anterior != fd_cpu) shutdown(fd_anterior, SHUT_RDWR);

    if (proceso_recuperado != NULL)
        log_info(logger, "## (%u) Pasa del estado EXEC al estado READY",
                 proceso_recuperado->pid);
    log_info(logger, "## CPU %d Conectada", cpu_id);
    return cpu;
}

static void desconectar_cpu(t_cpu_ks* cpu, int fd_atendido) {
    t_process* proceso = NULL;

    pthread_mutex_lock(&mutex_planificacion);
    if (!cpu->conectado || cpu->fd != fd_atendido) {
        pthread_mutex_unlock(&mutex_planificacion);
        return;
    }

    if (cpu->ocupado) {
        t_list* exec = cola_locked(EXEC);
        for (int i = 0; i < list_size(exec); i++) {
            t_process* candidato = list_get(exec, i);
            if (candidato->pid == cpu->pid_ejecutando) {
                proceso = candidato;
                list_remove(exec, i);
                candidato->estado = READY;
                candidato->cpu_id = -1;
                if (compactacion_en_curso) {
                    list_add_in_index(cola_locked(READY), 0, candidato);
                    candidato->index = 0;
                } else {
                    candidato->index = list_add(cola_locked(READY), candidato);
                }
                break;
            }
        }
    }

    cpu->conectado = false;
    cpu->ocupado = false;
    cpu->desalojo_pendiente = false;
    cpu->dispatch_id++;
    pthread_cond_broadcast(&cond_cpus_desalojadas);

    pthread_mutex_unlock(&mutex_planificacion);

    if (proceso != NULL) {
        log_info(logger, "## (%u) Pasa del estado EXEC al estado READY", proceso->pid);
    }
    log_warning(logger, "CPU %d desconectada", cpu->id);
}

void planificarLargoPlazo(void) {
    while (true) {
        t_process* proceso = NULL;

        pthread_mutex_lock(&mutex_planificacion);
        t_list* nuevos = cola_locked(NEW);
        if (nuevos != NULL && list_size(nuevos) > 0) {
            proceso = list_remove(nuevos, 0);
            proceso->estado = READY;
            proceso->index = list_add(cola_locked(READY), proceso);
        }
        pthread_mutex_unlock(&mutex_planificacion);

        if (proceso == NULL) break;
        log_info(logger, "## (%u) Pasa del estado NEW al estado READY", proceso->pid);
    }

    planificarCortoPlazo();
}

void planificarCortoPlazo(void) {
    if (!scheduler_activo || compactacion_en_curso) return;

    while (true) {
        t_cpu_ks* cpu = NULL;
        t_process* proceso = NULL;
        bool con_quantum = false;
        uint64_t dispatch_id = 0;

        pthread_mutex_lock(&mutex_planificacion);

        /* La compactación puede comenzar después del chequeo rápido de la
         * entrada. Se vuelve a validar bajo el mismo mutex con el que se
         * reservan CPUs para impedir despachos durante la barrera. */
        if (!scheduler_activo || compactacion_en_curso) {
            pthread_mutex_unlock(&mutex_planificacion);
            break;
        }

        cpu = cpu_libre_locked();
        int posicion_ready = -1;
        proceso = proceso_ready_segun_algoritmo_locked(&posicion_ready);

        if (cpu == NULL || proceso == NULL || posicion_ready < 0) {
            pthread_mutex_unlock(&mutex_planificacion);
            break;
        }

        list_remove(cola_locked(READY), posicion_ready);
        proceso->estado = EXEC;
        proceso->cpu_id = cpu->id;
        proceso->index = list_add(cola_locked(EXEC), proceso);

        cpu->ocupado = true;
        cpu->desalojo_pendiente = false;
        cpu->pid_ejecutando = proceso->pid;
        cpu->dispatch_id++;
        dispatch_id = cpu->dispatch_id;
        con_quantum = usa_quantum(proceso);

        /* Se toma el mutex de envío antes de liberar planificación. Si una
         * compactación empieza justo ahora, su interrupción quedará detrás
         * del PID y la CPU nunca recibirá un desalojo para un proceso que aún
         * no conoce. */
        pthread_mutex_lock(&cpu->mutex_envio);
        pthread_mutex_unlock(&mutex_planificacion);

        log_info(logger, "## (%u) Pasa del estado READY al estado EXEC", proceso->pid);

        bool pid_enviado = enviar_pid_cpu_con_mutex_tomado(cpu, proceso->pid);
        pthread_mutex_unlock(&cpu->mutex_envio);
        if (!pid_enviado) {
            log_error(logger, "No se pudo enviar el PID %u a la CPU %d", proceso->pid, cpu->id);

            pthread_mutex_lock(&mutex_planificacion);
            int pos_exec = posicion_proceso_locked(cola_locked(EXEC), proceso);
            if (pos_exec >= 0) list_remove(cola_locked(EXEC), pos_exec);
            proceso->estado = READY;
            proceso->cpu_id = -1;
            proceso->index = list_add(cola_locked(READY), proceso);
            cpu->ocupado = false;
            cpu->conectado = false;
            cpu->dispatch_id++;
            pthread_mutex_unlock(&mutex_planificacion);

            log_info(logger, "## (%u) Pasa del estado EXEC al estado READY", proceso->pid);
            continue;
        }

        if (con_quantum)
            iniciar_quantum_si_corresponde(cpu, proceso, dispatch_id);
    }

    evaluar_desalojo_por_prioridad();
}

void evaluar_desalojo_por_prioridad(void) {
    if (!string_equals_ignore_case(config_ks.planification_algorithm, "CMN") ||
        !string_equals_ignore_case(config_ks.queue_preemption, "TRUE") ||
        compactacion_en_curso) return;

    t_cpu_ks* cpu_a_desalojar = NULL;
    t_process* ready_prioritario = NULL;
    uint32_t pid_desalojado = 0;
    uint32_t prioridad_desalojada = 0;

    pthread_mutex_lock(&mutex_planificacion);

    int pos_ready = -1;
    ready_prioritario = proceso_ready_segun_algoritmo_locked(&pos_ready);
    if (ready_prioritario != NULL) {
        for (int i = 0; i < list_size(lista_cpus_ks); i++) {
            t_cpu_ks* cpu = list_get(lista_cpus_ks, i);
            if (!cpu->conectado || !cpu->ocupado || cpu->desalojo_pendiente) continue;

            t_process* ejecutando = NULL;
            t_list* exec = cola_locked(EXEC);
            for (int j = 0; j < list_size(exec); j++) {
                t_process* candidato = list_get(exec, j);
                if (candidato->pid == cpu->pid_ejecutando) {
                    ejecutando = candidato;
                    break;
                }
            }

            if (ejecutando == NULL ||
                ready_prioritario->prioridad_actual >= ejecutando->prioridad_actual) continue;

            if (cpu_a_desalojar == NULL ||
                ejecutando->prioridad_actual > prioridad_desalojada) {
                cpu_a_desalojar = cpu;
                pid_desalojado = ejecutando->pid;
                prioridad_desalojada = ejecutando->prioridad_actual;
            }
        }

        if (cpu_a_desalojar != NULL) cpu_a_desalojar->desalojo_pendiente = true;
    }

    pthread_mutex_unlock(&mutex_planificacion);

    if (cpu_a_desalojar != NULL) {
        char motivo[128];
        snprintf(motivo, sizeof(motivo), "Desalojo por proceso %u de prioridad %u",
                 ready_prioritario->pid, ready_prioritario->prioridad_actual);

        bool aplicada = false;
        if (enviar_interrupcion_cpu(cpu_a_desalojar, pid_desalojado,
                                    DESALOJO_PRIORIDAD, motivo, &aplicada)) {
            if (aplicada) {
                log_info(logger,
                         "## (%u) Prioridad: %u - Desalojado por cola más prioritaria por el proceso %u con prioridad %u",
                         pid_desalojado, prioridad_desalojada,
                         ready_prioritario->pid, ready_prioritario->prioridad_actual);
            }
        } else {
            log_error(logger, "No se pudo interrumpir la CPU %d por prioridad",
                      cpu_a_desalojar->id);
            shutdown(cpu_a_desalojar->fd, SHUT_RDWR);
        }
    }
}

bool desalojar_cpus_para_compactacion(void) {
    t_list* a_interrumpir = list_create();

    pthread_mutex_lock(&mutex_planificacion);
    compactacion_en_curso = true;

    for (int i = 0; i < list_size(lista_cpus_ks); i++) {
        t_cpu_ks* cpu = list_get(lista_cpus_ks, i);
        if (cpu->conectado && cpu->ocupado && !cpu->desalojo_pendiente) {
            cpu->desalojo_pendiente = true;
            list_add(a_interrumpir, cpu);
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);

    log_info(logger, "## Inicio de compactación");

    for (int i = 0; i < list_size(a_interrumpir); i++) {
        t_cpu_ks* cpu = list_get(a_interrumpir, i);
        bool aplicada = false;
        if (!enviar_interrupcion_cpu(cpu, cpu->pid_ejecutando,
                                     DESALOJO_COMPACTACION,
                                     "Desalojo por compactación", &aplicada)) {
            log_error(logger, "No se pudo desalojar la CPU %d para compactar; se marca desconectada",
                      cpu->id);
            shutdown(cpu->fd, SHUT_RDWR);
        }
    }
    list_destroy(a_interrumpir);

    pthread_mutex_lock(&mutex_planificacion);
    while (scheduler_activo) {
        bool hay_ocupadas = false;
        for (int i = 0; i < list_size(lista_cpus_ks); i++) {
            t_cpu_ks* cpu = list_get(lista_cpus_ks, i);
            if (cpu->conectado && cpu->ocupado) {
                hay_ocupadas = true;
                break;
            }
        }
        if (!hay_ocupadas) break;
        pthread_cond_wait(&cond_cpus_desalojadas, &mutex_planificacion);
    }
    pthread_mutex_unlock(&mutex_planificacion);

    return scheduler_activo;
}


static void iniciar_quantum_si_corresponde(t_cpu_ks* cpu, t_process* proceso,
                                            uint64_t dispatch_id) {
    if (!usa_quantum(proceso) || config_ks.rr_quantum <= 0) return;

    t_quantum_args* args = malloc(sizeof(t_quantum_args));
    if (args == NULL) {
        log_error(logger, "No se pudo reservar memoria para el temporizador de quantum");
        return;
    }

    args->cpu = cpu;
    args->pid = proceso->pid;
    args->dispatch_id = dispatch_id;
    args->quantum_ms = (uint32_t) config_ks.rr_quantum;

    pthread_t hilo_quantum;
    pthread_mutex_lock(&mutex_temporizadores);
    bool puede_crearse = !detener_temporizadores;
    if (puede_crearse) temporizadores_activos++;
    pthread_mutex_unlock(&mutex_temporizadores);

    if (puede_crearse &&
        pthread_create(&hilo_quantum, NULL, controlar_quantum, args) == 0) {
        pthread_detach(hilo_quantum);
        return;
    }

    if (puede_crearse) {
        pthread_mutex_lock(&mutex_temporizadores);
        temporizadores_activos--;
        pthread_cond_broadcast(&cond_temporizadores);
        pthread_mutex_unlock(&mutex_temporizadores);
    }
    free(args);
}

/* Una syscall que no bloquea retorna al mismo proceso. La CPU de este TP
 * abandona su ciclo al informar una syscall, por lo que el Scheduler debe
 * volver a despachar el mismo PID para modelar ese retorno. Hacerlo de forma
 * directa evita que, después de MUTEX_UNLOCK, la restauración de la prioridad
 * original deje al dueño inanido antes de ejecutar su siguiente instrucción. */
static bool continuar_en_misma_cpu(t_cpu_ks* cpu, t_process* proceso) {
    if (cpu == NULL || proceso == NULL) return false;

    uint64_t dispatch_id = 0;

    pthread_mutex_lock(&mutex_planificacion);
    if (!scheduler_activo || compactacion_en_curso ||
        !cpu->conectado || cpu->ocupado || proceso->estado != EXEC) {
        pthread_mutex_unlock(&mutex_planificacion);
        return false;
    }

    proceso->cpu_id = cpu->id;
    cpu->ocupado = true;
    cpu->desalojo_pendiente = false;
    cpu->pid_ejecutando = proceso->pid;
    cpu->dispatch_id++;
    dispatch_id = cpu->dispatch_id;

    /* Mismo orden de locks que el despacho normal: planificación -> envío. */
    pthread_mutex_lock(&cpu->mutex_envio);
    pthread_mutex_unlock(&mutex_planificacion);

    bool enviado = enviar_pid_cpu_con_mutex_tomado(cpu, proceso->pid);
    pthread_mutex_unlock(&cpu->mutex_envio);

    if (!enviado) {
        log_error(logger, "No se pudo continuar el PID %u en la CPU %d",
                  proceso->pid, cpu->id);

        pthread_mutex_lock(&mutex_planificacion);
        int pos_exec = posicion_proceso_locked(cola_locked(EXEC), proceso);
        if (pos_exec >= 0) list_remove(cola_locked(EXEC), pos_exec);
        proceso->estado = READY;
        proceso->cpu_id = -1;
        proceso->index = list_add(cola_locked(READY), proceso);
        cpu->ocupado = false;
        cpu->conectado = false;
        cpu->desalojo_pendiente = false;
        cpu->pid_ejecutando = 0;
        cpu->dispatch_id++;
        pthread_cond_broadcast(&cond_cpus_desalojadas);
        pthread_mutex_unlock(&mutex_planificacion);

        log_info(logger, "## (%u) Pasa del estado EXEC al estado READY", proceso->pid);
        shutdown(cpu->fd, SHUT_RDWR);
        return false;
    }

    iniciar_quantum_si_corresponde(cpu, proceso, dispatch_id);
    return true;
}

static void* controlar_quantum(void* args_ptr) {
    t_quantum_args* args = args_ptr;

    struct timespec limite;
    clock_gettime(CLOCK_REALTIME, &limite);
    uint64_t nanosegundos = (uint64_t) limite.tv_nsec +
                            (uint64_t) args->quantum_ms * 1000000ULL;
    limite.tv_sec += (time_t) (nanosegundos / 1000000000ULL);
    limite.tv_nsec = (long) (nanosegundos % 1000000000ULL);

    pthread_mutex_lock(&mutex_temporizadores);
    while (!detener_temporizadores) {
        int resultado = pthread_cond_timedwait(
            &cond_temporizadores, &mutex_temporizadores, &limite);
        if (resultado == ETIMEDOUT) break;
    }
    bool cancelado = detener_temporizadores;
    pthread_mutex_unlock(&mutex_temporizadores);

    bool corresponde_interrumpir = false;

    if (!cancelado && scheduler_activo) {
        pthread_mutex_lock(&mutex_planificacion);
        if (args->cpu->conectado && args->cpu->ocupado &&
            !args->cpu->desalojo_pendiente &&
            args->cpu->pid_ejecutando == args->pid &&
            args->cpu->dispatch_id == args->dispatch_id) {
            args->cpu->desalojo_pendiente = true;
            corresponde_interrumpir = true;
        }
        pthread_mutex_unlock(&mutex_planificacion);
    }

    if (corresponde_interrumpir) {
        bool aplicada = false;
        if (!enviar_interrupcion_cpu(args->cpu, args->pid, FIN_QUANTUM,
                                     "Desalojo por fin de quantum", &aplicada)) {
            log_error(logger, "No se pudo interrumpir la CPU %d por fin de quantum",
                      args->cpu->id);
            shutdown(args->cpu->fd, SHUT_RDWR);
        }
    }

    free(args);

    pthread_mutex_lock(&mutex_temporizadores);
    temporizadores_activos--;
    pthread_cond_broadcast(&cond_temporizadores);
    pthread_mutex_unlock(&mutex_temporizadores);
    return NULL;
}

void detener_temporizadores_quantum(void) {
    pthread_mutex_lock(&mutex_temporizadores);
    detener_temporizadores = true;
    pthread_cond_broadcast(&cond_temporizadores);
    while (temporizadores_activos > 0)
        pthread_cond_wait(&cond_temporizadores, &mutex_temporizadores);
    pthread_mutex_unlock(&mutex_temporizadores);
}

static bool enviar_pid_cpu_con_mutex_tomado(t_cpu_ks* cpu, uint32_t pid) {
    t_pid* payload = pid_create(pid);
    t_paquete* paquete = paquete_create(PID, pid_serializar(payload));
    int enviados = paquete_send(paquete, cpu->fd);
    paquete_destroy(paquete);
    pid_destroy(payload);
    return enviados > 0;
}

static bool enviar_interrupcion_cpu(t_cpu_ks* cpu, uint32_t pid,
                                    t_codigo_interrupcion codigo, const char* motivo,
                                    bool* aplicada_out) {
    if (aplicada_out != NULL) *aplicada_out = false;

    t_interrupcion* payload = interrupcion_create(pid, codigo, (char*) motivo);
    t_paquete* paquete = paquete_create(INTERRUPCION, interrupcion_serializar(payload));

    /* El fd puede ser reemplazado por una reconexión con el mismo ID. Se
     * valida y se congela la asociación CPU/PID con el mismo orden de locks
     * usado por dispatch y reconexión: planificación -> envío. Así una
     * interrupción vieja jamás termina en la conexión nueva. */
    pthread_mutex_lock(&mutex_planificacion);
    bool vigente = cpu->conectado && cpu->ocupado &&
                   cpu->pid_ejecutando == pid && cpu->desalojo_pendiente;
    if (!vigente) {
        pthread_mutex_unlock(&mutex_planificacion);
        paquete_destroy(paquete);
        interrupcion_destroy(payload);
        return true; /* Ya no hace falta interrumpir. */
    }

    pthread_mutex_lock(&cpu->mutex_envio);
    int fd = cpu->fd;
    pthread_mutex_unlock(&mutex_planificacion);

    int enviados = paquete_send(paquete, fd);
    pthread_mutex_unlock(&cpu->mutex_envio);

    if (aplicada_out != NULL) *aplicada_out = enviados > 0;
    paquete_destroy(paquete);
    interrupcion_destroy(payload);
    return enviados > 0;
}

static void liberar_cpu(t_cpu_ks* cpu, uint32_t pid) {
    pthread_mutex_lock(&mutex_planificacion);
    if (cpu->ocupado && cpu->pid_ejecutando == pid) {
        cpu->ocupado = false;
        cpu->desalojo_pendiente = false;
        cpu->pid_ejecutando = 0;
        cpu->dispatch_id++;
        pthread_cond_broadcast(&cond_cpus_desalojadas);
    }
    pthread_mutex_unlock(&mutex_planificacion);
}

static void procesar_retorno_interrupcion(t_cpu_ks* cpu, t_interrupcion* interrupcion) {
    t_process* proceso = obtener_por_pid(EXEC, interrupcion->pid);
    liberar_cpu(cpu, interrupcion->pid);

    if (proceso == NULL) {
        log_warning(logger, "CPU %d devolvió el PID %u, pero no estaba en EXEC",
                    cpu->id, interrupcion->pid);
        return;
    }

    /* Puede comenzar una compactación mientras ya había una interrupción de
     * quantum o prioridad en vuelo. Durante la barrera de compactación todo
     * proceso desalojado debe volver excepcionalmente al principio de READY,
     * sin importar cuál fue el código original de la interrupción. */
    pthread_mutex_lock(&mutex_planificacion);
    bool compactando = compactacion_en_curso;
    pthread_mutex_unlock(&mutex_planificacion);
    if (compactando && interrupcion->codigo != SEG_FAULT) {
        mover_a_ready_al_inicio(proceso);
        return;
    }

    switch (interrupcion->codigo) {
        case FIN_QUANTUM:
            mover_proceso(proceso, READY);
            log_info(logger, "## (%u) - Desalojado por fin de quantum", proceso->pid);
            break;

        case DESALOJO_PRIORIDAD:
            mover_proceso(proceso, READY);
            break;

        case DESALOJO_COMPACTACION:
            mover_a_ready_al_inicio(proceso);
            break;

        case SEG_FAULT:
            finalizar_proceso_scheduler(proceso, "Error: Segmentation Fault (SEG_FAULT)");
            break;

        default:
            log_warning(logger, "Interrupción desconocida para PID %u: %d",
                        interrupcion->pid, interrupcion->codigo);
            mover_proceso(proceso, READY);
            break;
    }
}

static void procesar_syscall(t_cpu_ks* cpu, t_instruccion* syscall) {
    t_process* proceso = obtener_por_pid(EXEC, syscall->pid);
    liberar_cpu(cpu, syscall->pid);

    if (proceso == NULL) {
        log_error(logger, "Se recibió una syscall del PID %u, pero no estaba en EXEC", syscall->pid);
        return;
    }

    log_info(logger, "## (%u) - Solicitó syscall: %s",
             syscall->pid, nombre_instruccion(syscall->codigo_instruccion));

    switch (syscall->codigo_instruccion) {
        case INIT_PROC: {
            if (list_size(syscall->argumentos) < 2) {
                finalizar_proceso_scheduler(proceso, "Error de argumentos en INIT_PROC");
                break;
            }

            char* path = list_get(syscall->argumentos, 0);
            uint32_t prioridad = (uint32_t) strtoul(list_get(syscall->argumentos, 1), NULL, 10);
            if (!prioridad_valida(prioridad)) {
                log_warning(logger,
                            "PID hijo con prioridad %u fuera del rango CMN [0, %d). Se crea, pero no será planificado",
                            prioridad, cantidad_colas_multinivel());
            }
            uint32_t pid_hijo = siguiente_pid();

            if (!memoria_iniciar_proceso(pid_hijo, path)) {
                log_error(logger, "No se pudo crear el proceso hijo PID %u", pid_hijo);
                reencolar_para_continuar(proceso);
                break;
            }

            t_process* hijo = crear_proceso_hijo(proceso, pid_hijo, prioridad, path);
            encolar(NEW, hijo);
            log_info(logger, "## (%u) Se crea el proceso - Estado: NEW", hijo->pid);

            reencolar_para_continuar(proceso);
            planificarLargoPlazo();
            break;
        }

        case MEM_ALLOC: {
            if (list_size(syscall->argumentos) < 2) {
                finalizar_proceso_scheduler(proceso, "Error de argumentos en MEM_ALLOC");
                break;
            }

            uint32_t id_segmento = (uint32_t) strtoul(list_get(syscall->argumentos, 0), NULL, 10);
            uint32_t tamanio = (uint32_t) strtoul(list_get(syscall->argumentos, 1), NULL, 10);
            t_codigo_operacion respuesta = memoria_crear_segmento(proceso->pid, id_segmento, tamanio);

            if (respuesta == MEMORIA_OK) {
                reencolar_para_continuar(proceso);
            } else {
                finalizar_proceso_scheduler(proceso, "Error: Out of Memory");
            }
            break;
        }

        case MEM_FREE: {
            if (list_size(syscall->argumentos) < 1) {
                finalizar_proceso_scheduler(proceso, "Error de argumentos en MEM_FREE");
                break;
            }

            uint32_t id_segmento = (uint32_t) strtoul(list_get(syscall->argumentos, 0), NULL, 10);
            if (memoria_eliminar_segmento(proceso->pid, id_segmento)) {
                solicitar_planificacion_mediano();
                reencolar_para_continuar(proceso);
            } else {
                finalizar_proceso_scheduler(proceso, "Error al liberar segmento");
            }
            break;
        }

        case EXIT:
            finalizar_proceso_scheduler(proceso, "SUCCESS");
            break;

        case SLEEP: {
            if (list_size(syscall->argumentos) < 1) {
                finalizar_proceso_scheduler(proceso, "Error de argumentos en SLEEP");
                break;
            }

            uint32_t tiempo_ms =
                (uint32_t) strtoul(list_get(syscall->argumentos, 0), NULL, 10);
            if (!solicitar_io(proceso, IO_TIPO_SLEEP, 0, tiempo_ms))
                finalizar_proceso_scheduler(proceso, "No se pudo iniciar SLEEP");
            break;
        }

        case STDIN:
        case STDOUT: {
            if (list_size(syscall->argumentos) < 2) {
                finalizar_proceso_scheduler(
                    proceso,
                    syscall->codigo_instruccion == STDIN
                        ? "Error de argumentos en STDIN"
                        : "Error de argumentos en STDOUT");
                break;
            }

            /* La CPU valida la dirección con su MMU y reemplaza los nombres
             * de registro por los valores de dirección lógica y tamaño. */
            uint32_t direccion_logica =
                (uint32_t) strtoul(list_get(syscall->argumentos, 0), NULL, 10);
            uint32_t tamanio =
                (uint32_t) strtoul(list_get(syscall->argumentos, 1), NULL, 10);
            t_tipo_interfaz_io tipo =
                syscall->codigo_instruccion == STDIN
                    ? IO_TIPO_STDIN
                    : IO_TIPO_STDOUT;

            if (!solicitar_io(proceso, tipo, direccion_logica, tamanio))
                finalizar_proceso_scheduler(
                    proceso,
                    syscall->codigo_instruccion == STDIN
                        ? "No se pudo iniciar STDIN"
                        : "No se pudo iniciar STDOUT");
            break;
        }

        case MUTEX_CREATE: {
            char* nombre = list_size(syscall->argumentos) > 0
                               ? list_get(syscall->argumentos, 0)
                               : NULL;
            if (!mutex_crear(proceso, nombre))
                finalizar_proceso_scheduler(proceso, "Error al crear Mutex");
            break;
        }

        case MUTEX_LOCK: {
            char* nombre = list_size(syscall->argumentos) > 0
                               ? list_get(syscall->argumentos, 0)
                               : NULL;
            if (!mutex_tomar(proceso, nombre))
                finalizar_proceso_scheduler(proceso, "Error al tomar Mutex");
            break;
        }

        case MUTEX_UNLOCK: {
            char* nombre = list_size(syscall->argumentos) > 0
                               ? list_get(syscall->argumentos, 0)
                               : NULL;
            if (!mutex_liberar(proceso, nombre)) {
                finalizar_proceso_scheduler(proceso, "Error al liberar Mutex");
            } else if (!continuar_en_misma_cpu(cpu, proceso)) {
                /* Si comenzó una compactación o la CPU dejó de estar
                 * disponible, se conserva el comportamiento seguro normal. */
                reencolar_para_continuar(proceso);
            }
            break;
        }

        default:
            finalizar_proceso_scheduler(proceso, "Syscall desconocida");
            break;
    }
}

static void reencolar_para_continuar(t_process* proceso) {
    if (mover_proceso(proceso, READY)) evaluar_desalojo_por_prioridad();
}

static bool mover_a_ready_al_inicio(t_process* proceso) {
    if (proceso == NULL) return false;

    pthread_mutex_lock(&mutex_planificacion);
    t_estado_proceso origen = proceso->estado;
    t_list* cola_origen = cola_locked(origen);
    int posicion = posicion_proceso_locked(cola_origen, proceso);
    if (posicion < 0) {
        pthread_mutex_unlock(&mutex_planificacion);
        return false;
    }

    list_remove(cola_origen, posicion);
    proceso->estado = READY;
    proceso->cpu_id = -1;
    list_add_in_index(cola_locked(READY), 0, proceso);
    proceso->index = 0;
    pthread_mutex_unlock(&mutex_planificacion);

    log_info(logger, "## (%u) Pasa del estado %s al estado READY",
             proceso->pid, estado_a_string(origen));
    return true;
}

void finalizar_proceso_scheduler(t_process* proceso, const char* motivo) {
    if (proceso == NULL) return;

    pthread_mutex_lock(&mutex_planificacion);
    if (proceso->estado == PROC_EXIT || proceso->finalizando) {
        pthread_mutex_unlock(&mutex_planificacion);
        return;
    }
    proceso->finalizando = true;
    proceso->io_pendiente = false;
    proceso->io_enviada = false;
    proceso->stdin_escritura_pendiente = false;
    free(proceso->stdin_datos_pendientes);
    proceso->stdin_datos_pendientes = NULL;
    proceso->stdin_cantidad_pendiente = 0;
    free(proceso->stdout_datos_pendientes);
    proceso->stdout_datos_pendientes = NULL;
    proceso->stdout_cantidad_pendiente = 0;
    pthread_cond_broadcast(&cond_estado_mediano);
    pthread_mutex_unlock(&mutex_planificacion);

    /* La terminación de un proceso no puede dejar mutex tomados ni entradas
     * colgando en colas de espera. */
    mutex_finalizar_proceso(proceso);

    if (!memoria_finalizar_proceso(proceso->pid)) {
        log_warning(logger, "Kernel Memory no confirmó la finalización del PID %u",
                    proceso->pid);
    }

    t_estado_proceso origen = proceso->estado;
    pthread_mutex_lock(&mutex_planificacion);
    bool movido = mover_proceso_sin_lock(proceso, PROC_EXIT, &origen);
    proceso->cpu_id = -1;
    proceso->motivo_bloqueo = BLOQUEO_NINGUNO;
    proceso->mutex_esperado = NULL;
    pthread_mutex_unlock(&mutex_planificacion);

    if (movido)
        log_info(logger, "## (%u) Pasa del estado %s al estado EXIT",
                 proceso->pid, estado_a_string(origen));
    log_info(logger, "## (%u) finalizó su ejecución con motivo de %s",
             proceso->pid, motivo);

    solicitar_planificacion_mediano();
    planificarCortoPlazo();
}

t_process* crear_proceso_nuevo(uint32_t pid, int32_t ppid, uint32_t prioridad,
                                t_tipo_proc tipo, const char* path) {
    t_process* proceso = calloc(1, sizeof(t_process));
    proceso->pid = pid;
    proceso->ppid = ppid;
    proceso->prioridad_original = prioridad;
    proceso->prioridad_actual = prioridad;
    proceso->tipo = tipo;
    proceso->estado = NEW;
    proceso->path = path == NULL ? NULL : strdup(path);
    proceso->index = -1;
    proceso->cpu_id = -1;
    proceso->io_tipo = IO_TIPO_INVALIDO;
    proceso->motivo_bloqueo = BLOQUEO_NINGUNO;
    proceso->bloqueo_id = 0;
    proceso->memoria_suspendida = false;
    proceso->mutex_esperado = NULL;
    return proceso;
}

t_process* crear_proceso_hijo(t_process* padre, uint32_t pid,
                               uint32_t prioridad, const char* path) {
    return crear_proceso_nuevo(pid, padre == NULL ? -1 : (int32_t) padre->pid,
                               prioridad, padre == NULL ? p_CPU : padre->tipo, path);
}

static uint32_t siguiente_pid(void) {
    pthread_mutex_lock(&mutex_planificacion);
    uint32_t pid = ++next_pid;
    pthread_mutex_unlock(&mutex_planificacion);
    return pid;
}

static bool prioridad_valida(uint32_t prioridad) {
    if (!string_equals_ignore_case(config_ks.planification_algorithm, "CMN")) return true;
    return prioridad < (uint32_t) cantidad_colas_multinivel();
}

const char* nombre_instruccion(t_codigo_instruccion codigo) {
    switch (codigo) {
        case MUTEX_CREATE: return "MUTEX_CREATE";
        case MUTEX_LOCK:   return "MUTEX_LOCK";
        case MUTEX_UNLOCK: return "MUTEX_UNLOCK";
        case MEM_ALLOC:    return "MEM_ALLOC";
        case MEM_FREE:     return "MEM_FREE";
        case SLEEP:        return "SLEEP";
        case STDOUT:       return "STDOUT";
        case STDIN:        return "STDIN";
        case INIT_PROC:    return "INIT_PROC";
        case EXIT:         return "EXIT";
        default:           return "DESCONOCIDA";
    }
}