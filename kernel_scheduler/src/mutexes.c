#include "../include/mutexes.h"
#include "../include/atencion_cpu.h"
#include "../include/planificacion_mediano.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    t_process* proceso;
    uint32_t anterior;
    uint32_t nueva;
} t_cambio_prioridad;

typedef struct {
    t_mutex_ks* mutex;
    t_process* nuevo_duenio;
} t_transferencia_mutex;

static t_mutex_ks* buscar_mutex_sin_lock(const char* nombre);
static bool quitar_de_espera_sin_lock(t_mutex_ks* mutex, t_process* proceso);
static void continuar_proceso(t_process* proceso);
static t_process* transferir_a_siguiente_sin_lock(t_mutex_ks* mutex);

static t_mutex_ks* buscar_mutex_sin_lock(const char* nombre) {
    for (int i = 0; lista_mutexes_ks != NULL && i < list_size(lista_mutexes_ks); i++) {
        t_mutex_ks* mutex = list_get(lista_mutexes_ks, i);
        if (strcmp(mutex->nombre, nombre) == 0) return mutex;
    }
    return NULL;
}

bool mutex_crear(t_process* proceso, const char* nombre) {
    if (proceso == NULL || nombre == NULL || *nombre == '\0') return false;

    pthread_mutex_lock(&mutex_planificacion);
    t_mutex_ks* mutex = buscar_mutex_sin_lock(nombre);
    if (mutex == NULL) {
        mutex = calloc(1, sizeof(t_mutex_ks));
        mutex->nombre = strdup(nombre);
        mutex->cola_espera = list_create();
        list_add(lista_mutexes_ks, mutex);
    }
    pthread_mutex_unlock(&mutex_planificacion);

    continuar_proceso(proceso);
    return true;
}

bool mutex_tomar(t_process* proceso, const char* nombre) {
    if (proceso == NULL || nombre == NULL || *nombre == '\0') return false;

    t_mutex_ks* mutex = NULL;
    bool tomado = false;
    bool bloqueado = false;
    bool ya_era_duenio = false;

    /* La consulta del dueño y la transición a BLOCK deben ser atómicas. De
     * otro modo el dueño podría liberar el mutex entre ambas operaciones y
     * dejar al proceso fuera de toda cola. */
    pthread_mutex_lock(&mutex_planificacion);
    mutex = buscar_mutex_sin_lock(nombre);
    if (mutex != NULL) {
        if (mutex->duenio == NULL) {
            mutex->duenio = proceso;
            tomado = true;
        } else if (mutex->duenio == proceso) {
            ya_era_duenio = true;
        } else if (proceso->estado == EXEC) {
            t_estado_proceso origen;
            if (mover_proceso_sin_lock(proceso, BLOCK, &origen)) {
                proceso->cpu_id = -1;
                proceso->motivo_bloqueo = BLOQUEO_MUTEX;
                proceso->mutex_esperado = mutex;
                list_add(mutex->cola_espera, proceso);
                bloqueado = true;
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);

    if (mutex == NULL) {
        log_error(logger, "PID %u intentó tomar un Mutex inexistente: %s",
                  proceso->pid, nombre);
        return false;
    }
    if (ya_era_duenio) {
        log_error(logger, "PID %u intentó volver a tomar el Mutex %s",
                  proceso->pid, nombre);
        return false;
    }

    if (tomado) {
        log_info(logger, "## (%u) Toma el Mutex %s", proceso->pid, nombre);
        continuar_proceso(proceso);
        return true;
    }

    if (!bloqueado) return false;

    log_info(logger, "## (%u) Pasa del estado EXEC al estado BLOCK", proceso->pid);
    registrar_bloqueo_para_suspension(proceso);
    recalcular_herencia_prioridades();
    return true;
}

bool mutex_liberar(t_process* proceso, const char* nombre) {
    if (proceso == NULL || nombre == NULL) return false;

    t_mutex_ks* mutex = NULL;
    t_process* nuevo_duenio = NULL;

    pthread_mutex_lock(&mutex_planificacion);
    mutex = buscar_mutex_sin_lock(nombre);
    if (mutex == NULL || mutex->duenio != proceso) {
        pthread_mutex_unlock(&mutex_planificacion);
        log_error(logger, "PID %u intentó liberar un Mutex que no posee: %s",
                  proceso->pid, nombre);
        return false;
    }

    mutex->duenio = NULL;
    nuevo_duenio = transferir_a_siguiente_sin_lock(mutex);
    pthread_mutex_unlock(&mutex_planificacion);

    log_info(logger, "## (%u) Libera el Mutex %s", proceso->pid, nombre);

    if (nuevo_duenio != NULL) {
        log_info(logger, "## (%u) Toma el Mutex %s", nuevo_duenio->pid, nombre);
        /* No despachar todavía: primero debe retornar la syscall al proceso
         * que liberó el Mutex. Con una sola CPU, planificar aquí le roba la
         * CPU al dueño y puede dejarlo inanido al restaurar su prioridad. */
        desbloquear_proceso_sin_planificar(nuevo_duenio, false);
    }

    recalcular_herencia_prioridades();
    /* MUTEX_UNLOCK no bloquea: el caller decide cómo retornar el proceso a
     * ejecución. En particular, puede continuarlo en la misma CPU sin pasar
     * por READY y sin exponerlo a inanición por restaurar su prioridad. */
    return true;
}

static void continuar_proceso(t_process* proceso) {
    if (mover_proceso(proceso, READY)) {
        evaluar_desalojo_por_prioridad();
        planificarCortoPlazo();
    }
}

static t_process* transferir_a_siguiente_sin_lock(t_mutex_ks* mutex) {
    while (list_size(mutex->cola_espera) > 0) {
        t_process* siguiente = list_remove(mutex->cola_espera, 0);
        if (siguiente->finalizando || siguiente->estado == PROC_EXIT) continue;
        mutex->duenio = siguiente;
        siguiente->mutex_esperado = NULL;
        return siguiente;
    }
    return NULL;
}

static bool quitar_de_espera_sin_lock(t_mutex_ks* mutex, t_process* proceso) {
    for (int i = 0; i < list_size(mutex->cola_espera); i++) {
        if (list_get(mutex->cola_espera, i) == proceso) {
            list_remove(mutex->cola_espera, i);
            return true;
        }
    }
    return false;
}

void mutex_finalizar_proceso(t_process* proceso) {
    if (proceso == NULL) return;

    t_list* transferencias = list_create();

    pthread_mutex_lock(&mutex_planificacion);
    for (int i = 0; lista_mutexes_ks != NULL && i < list_size(lista_mutexes_ks); i++) {
        t_mutex_ks* mutex = list_get(lista_mutexes_ks, i);
        quitar_de_espera_sin_lock(mutex, proceso);

        if (mutex->duenio == proceso) {
            mutex->duenio = NULL;
            t_process* nuevo = transferir_a_siguiente_sin_lock(mutex);
            t_transferencia_mutex* transferencia = malloc(sizeof(t_transferencia_mutex));
            transferencia->mutex = mutex;
            transferencia->nuevo_duenio = nuevo;
            list_add(transferencias, transferencia);
        }
    }
    proceso->mutex_esperado = NULL;
    pthread_mutex_unlock(&mutex_planificacion);

    for (int i = 0; i < list_size(transferencias); i++) {
        t_transferencia_mutex* transferencia = list_get(transferencias, i);
        log_info(logger, "## (%u) Libera el Mutex %s",
                 proceso->pid, transferencia->mutex->nombre);
        if (transferencia->nuevo_duenio != NULL) {
            log_info(logger, "## (%u) Toma el Mutex %s",
                     transferencia->nuevo_duenio->pid,
                     transferencia->mutex->nombre);
            desbloquear_proceso(transferencia->nuevo_duenio, false);
        }
        free(transferencia);
    }
    list_destroy(transferencias);

    recalcular_herencia_prioridades();
}

void recalcular_herencia_prioridades(void) {
    t_list* procesos_y_valores = list_create();

    pthread_mutex_lock(&mutex_planificacion);

    /* Guardamos la prioridad efectiva previa y restauramos la original. */
    for (int estado = NEW; estado < PROC_EXIT; estado++) {
        t_list* cola = obtener_cola_sin_lock((t_estado_proceso) estado);
        for (int i = 0; cola != NULL && i < list_size(cola); i++) {
            t_process* proceso = list_get(cola, i);
            t_cambio_prioridad* valor = malloc(sizeof(t_cambio_prioridad));
            valor->proceso = proceso;
            valor->anterior = proceso->prioridad_actual;
            valor->nueva = proceso->prioridad_original;
            list_add(procesos_y_valores, valor);
            proceso->prioridad_actual = proceso->prioridad_original;
        }
    }

    /* Propagamos hasta un punto fijo para cubrir herencia transitiva. */
    bool cambio;
    do {
        cambio = false;
        for (int i = 0; lista_mutexes_ks != NULL && i < list_size(lista_mutexes_ks); i++) {
            t_mutex_ks* mutex = list_get(lista_mutexes_ks, i);
            if (mutex->duenio == NULL || mutex->duenio->finalizando) continue;

            for (int j = 0; j < list_size(mutex->cola_espera); j++) {
                t_process* esperando = list_get(mutex->cola_espera, j);
                if (esperando->finalizando) continue;
                if (esperando->prioridad_actual < mutex->duenio->prioridad_actual) {
                    mutex->duenio->prioridad_actual = esperando->prioridad_actual;
                    cambio = true;
                }
            }
        }
    } while (cambio);

    for (int i = 0; i < list_size(procesos_y_valores); i++) {
        t_cambio_prioridad* valor = list_get(procesos_y_valores, i);
        valor->nueva = valor->proceso->prioridad_actual;
    }

    pthread_mutex_unlock(&mutex_planificacion);

    for (int i = 0; i < list_size(procesos_y_valores); i++) {
        t_cambio_prioridad* valor = list_get(procesos_y_valores, i);
        if (valor->anterior != valor->nueva) {
            log_info(logger, "## %u Cambio de prioridad: %u - %u",
                     valor->proceso->pid, valor->anterior, valor->nueva);
        }
        free(valor);
    }
    list_destroy(procesos_y_valores);

    evaluar_desalojo_por_prioridad();
}