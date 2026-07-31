#include "../include/planificacion_mediano.h"
#include "../include/comunicacion_km.h"
#include "../include/atencion_cpu.h"

#include <errno.h>
#include <stdlib.h>
#include <time.h>

static pthread_t hilo_mediano;
static pthread_mutex_t mutex_evento_mediano = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond_evento_mediano = PTHREAD_COND_INITIALIZER;
static bool hilo_mediano_iniciado = false;
static bool detener_mediano = false;
static bool reintentar_dessuspension = false;

static void* planificador_mediano_worker(void* _);
static t_process* reservar_proceso_para_suspender(void);
static void ejecutar_suspension(t_process* proceso);
static void ejecutar_dessuspensiones(void);
static bool ordenar_suspendidos(void* a, void* b);
static struct timespec timeout_corto(void);

bool iniciar_planificador_mediano(void) {
    pthread_mutex_lock(&mutex_evento_mediano);
    if (hilo_mediano_iniciado) {
        pthread_mutex_unlock(&mutex_evento_mediano);
        return true;
    }
    detener_mediano = false;
    reintentar_dessuspension = false;
    hilo_mediano_iniciado = true;
    pthread_mutex_unlock(&mutex_evento_mediano);

    if (pthread_create(&hilo_mediano, NULL, planificador_mediano_worker, NULL) != 0) {
        pthread_mutex_lock(&mutex_evento_mediano);
        hilo_mediano_iniciado = false;
        pthread_mutex_unlock(&mutex_evento_mediano);
        return false;
    }
    return true;
}

void detener_planificador_mediano(void) {
    pthread_mutex_lock(&mutex_evento_mediano);
    bool iniciado = hilo_mediano_iniciado;
    detener_mediano = true;
    pthread_cond_broadcast(&cond_evento_mediano);
    pthread_mutex_unlock(&mutex_evento_mediano);

    if (iniciado && !pthread_equal(pthread_self(), hilo_mediano))
        pthread_join(hilo_mediano, NULL);

    pthread_mutex_lock(&mutex_evento_mediano);
    hilo_mediano_iniciado = false;
    pthread_mutex_unlock(&mutex_evento_mediano);
}

void registrar_bloqueo_para_suspension(t_process* proceso) {
    if (proceso == NULL) return;

    pthread_mutex_lock(&mutex_planificacion);
    proceso->bloqueado_desde_ms = tiempo_monotonico_ms();
    proceso->bloqueo_id++;
    proceso->suspension_en_curso = false;
    proceso->suspension_reintentar_desde_ms = 0;
    proceso->desbloqueo_pendiente = false;
    proceso->desbloqueo_pendiente_fue_io = false;
    pthread_mutex_unlock(&mutex_planificacion);

    pthread_mutex_lock(&mutex_evento_mediano);
    pthread_cond_broadcast(&cond_evento_mediano);
    pthread_mutex_unlock(&mutex_evento_mediano);
}

static t_resultado_desbloqueo desbloquear_proceso_impl(t_process* proceso,
                                                        bool fue_io,
                                                        bool planificar_ahora) {
    if (proceso == NULL) return DESBLOQUEO_ERROR;

    t_estado_proceso origen = proceso->estado;
    t_estado_proceso destino = origen;
    t_resultado_desbloqueo resultado = DESBLOQUEO_ERROR;

    pthread_mutex_lock(&mutex_planificacion);

    if (proceso->finalizando || proceso->estado == PROC_EXIT) {
        pthread_mutex_unlock(&mutex_planificacion);
        return DESBLOQUEO_ERROR;
    }

    origen = proceso->estado;
    proceso->motivo_bloqueo = BLOQUEO_NINGUNO;
    proceso->mutex_esperado = NULL;

    if (origen == BLOCK) {
        if (proceso->suspension_en_curso) {
            proceso->desbloqueo_pendiente = true;
            proceso->desbloqueo_pendiente_fue_io |= fue_io;
            resultado = DESBLOQUEO_DIFERIDO;
        } else if (mover_proceso_sin_lock(proceso, READY, NULL)) {
            destino = READY;
            resultado = DESBLOQUEO_A_READY;
        }
    } else if (origen == BLOCK_SUSP) {
        if (mover_proceso_sin_lock(proceso, READY_SUSP, NULL)) {
            destino = READY_SUSP;
            resultado = DESBLOQUEO_A_READY_SUSP;
        }
    }

    pthread_mutex_unlock(&mutex_planificacion);

    if (resultado == DESBLOQUEO_A_READY || resultado == DESBLOQUEO_A_READY_SUSP) {
        log_info(logger, "## (%u) Pasa del estado %s al estado %s",
                 proceso->pid, estado_a_string(origen), estado_a_string(destino));
        if (fue_io)
            log_info(logger, "## (%u) finalizó IO y pasa a %s",
                     proceso->pid, estado_a_string(destino));
    } else if (resultado == DESBLOQUEO_DIFERIDO && fue_io) {
        log_debug(logger,
                  "PID %u finalizó IO mientras se estaba suspendiendo; la transición queda diferida",
                  proceso->pid);
    }

    if (resultado == DESBLOQUEO_A_READY) {
        if (planificar_ahora) planificarCortoPlazo();
    } else if (resultado == DESBLOQUEO_A_READY_SUSP) {
        solicitar_planificacion_mediano();
    }

    return resultado;
}

t_resultado_desbloqueo desbloquear_proceso(t_process* proceso, bool fue_io) {
    return desbloquear_proceso_impl(proceso, fue_io, true);
}

t_resultado_desbloqueo desbloquear_proceso_sin_planificar(t_process* proceso,
                                                           bool fue_io) {
    return desbloquear_proceso_impl(proceso, fue_io, false);
}

void solicitar_planificacion_mediano(void) {
    pthread_mutex_lock(&mutex_evento_mediano);
    reintentar_dessuspension = true;
    pthread_cond_broadcast(&cond_evento_mediano);
    pthread_mutex_unlock(&mutex_evento_mediano);
}

static void* planificador_mediano_worker(void* _) {
    (void) _;

    while (true) {
        pthread_mutex_lock(&mutex_evento_mediano);
        struct timespec limite = timeout_corto();
        while (!detener_mediano && !reintentar_dessuspension) {
            int resultado = pthread_cond_timedwait(
                &cond_evento_mediano, &mutex_evento_mediano, &limite);
            if (resultado == ETIMEDOUT) break;
        }
        bool detener = detener_mediano;
        bool debe_dessuspender = reintentar_dessuspension;
        reintentar_dessuspension = false;
        pthread_mutex_unlock(&mutex_evento_mediano);

        if (detener || !scheduler_activo) break;

        t_process* a_suspender = NULL;
        while ((a_suspender = reservar_proceso_para_suspender()) != NULL) {
            ejecutar_suspension(a_suspender);
            if (!scheduler_activo) break;
        }

        if (debe_dessuspender && scheduler_activo) ejecutar_dessuspensiones();
    }

    return NULL;
}

static struct timespec timeout_corto(void) {
    struct timespec limite;
    clock_gettime(CLOCK_REALTIME, &limite);
    limite.tv_nsec += 100000000L; /* 100 ms, siempre bloqueado en condvar. */
    if (limite.tv_nsec >= 1000000000L) {
        limite.tv_sec++;
        limite.tv_nsec -= 1000000000L;
    }
    return limite;
}

static t_process* reservar_proceso_para_suspender(void) {
    t_process* elegido = NULL;
    uint64_t ahora = tiempo_monotonico_ms();
    uint64_t timeout = config_ks.suspension_timeout < 0
                           ? 0
                           : (uint64_t) config_ks.suspension_timeout;

    pthread_mutex_lock(&mutex_planificacion);
    t_list* bloqueados = obtener_cola_sin_lock(BLOCK);
    for (int i = 0; bloqueados != NULL && i < list_size(bloqueados); i++) {
        t_process* proceso = list_get(bloqueados, i);
        if (proceso->finalizando || proceso->suspension_en_curso ||
            proceso->memoria_suspendida || proceso->io_operacion_memoria_en_curso)
            continue;
        if (proceso->suspension_reintentar_desde_ms > ahora) continue;
        if (ahora - proceso->bloqueado_desde_ms < timeout) continue;

        proceso->suspension_en_curso = true;
        elegido = proceso;
        break;
    }
    pthread_mutex_unlock(&mutex_planificacion);
    return elegido;
}

static void ejecutar_suspension(t_process* proceso) {
    bool suspendido = memoria_suspender_proceso(proceso->pid);
    bool debe_planificar_corto = false;
    bool debe_reintentar_dessuspension = false;
    bool log_fin_io = false;
    t_estado_proceso origen = BLOCK;
    t_estado_proceso destino = BLOCK;

    pthread_mutex_lock(&mutex_planificacion);

    proceso->suspension_en_curso = false;
    pthread_cond_broadcast(&cond_estado_mediano);

    if (proceso->finalizando || proceso->estado == PROC_EXIT) {
        pthread_mutex_unlock(&mutex_planificacion);
        return;
    }

    if (proceso->estado != BLOCK) {
        pthread_mutex_unlock(&mutex_planificacion);
        return;
    }

    if (suspendido) {
        proceso->memoria_suspendida = true;
        proceso->suspendido_desde_ms = tiempo_monotonico_ms();
        destino = proceso->desbloqueo_pendiente ? READY_SUSP : BLOCK_SUSP;
        log_fin_io = proceso->desbloqueo_pendiente_fue_io;
        mover_proceso_sin_lock(proceso, destino, &origen);
        proceso->desbloqueo_pendiente = false;
        proceso->desbloqueo_pendiente_fue_io = false;
        debe_reintentar_dessuspension = true; /* Se liberó memoria principal. */
    } else if (proceso->desbloqueo_pendiente) {
        destino = READY;
        log_fin_io = proceso->desbloqueo_pendiente_fue_io;
        mover_proceso_sin_lock(proceso, READY, &origen);
        proceso->desbloqueo_pendiente = false;
        proceso->desbloqueo_pendiente_fue_io = false;
        debe_planificar_corto = true;
    } else if (!suspendido) {
        proceso->suspension_reintentar_desde_ms = tiempo_monotonico_ms() + 1000;
    }

    pthread_mutex_unlock(&mutex_planificacion);

    if (destino != BLOCK) {
        log_info(logger, "## (%u) Pasa del estado %s al estado %s",
                 proceso->pid, estado_a_string(origen), estado_a_string(destino));
        if (log_fin_io)
            log_info(logger, "## (%u) finalizó IO y pasa a %s",
                     proceso->pid, estado_a_string(destino));
    } else if (!suspendido) {
        log_warning(logger,
                    "Kernel Memory no pudo suspender el PID %u; permanece en BLOCK",
                    proceso->pid);
    }

    if (debe_planificar_corto) planificarCortoPlazo();
    if (debe_reintentar_dessuspension) solicitar_planificacion_mediano();
}

static bool ordenar_suspendidos(void* a, void* b) {
    t_process* pa = a;
    t_process* pb = b;
    if (pa->prioridad_actual != pb->prioridad_actual)
        return pa->prioridad_actual < pb->prioridad_actual;
    return pa->suspendido_desde_ms < pb->suspendido_desde_ms;
}

static void ejecutar_dessuspensiones(void) {
    t_list* candidatos = list_create();

    pthread_mutex_lock(&mutex_planificacion);
    t_list* suspendidos = obtener_cola_sin_lock(READY_SUSP);
    for (int i = 0; suspendidos != NULL && i < list_size(suspendidos); i++) {
        t_process* proceso = list_get(suspendidos, i);
        if (!proceso->finalizando && proceso->memoria_suspendida &&
            !proceso->dessuspension_en_curso)
            list_add(candidatos, proceso);
    }
    list_sort(candidatos, ordenar_suspendidos);
    pthread_mutex_unlock(&mutex_planificacion);

    for (int i = 0; scheduler_activo && i < list_size(candidatos); i++) {
        t_process* proceso = list_get(candidatos, i);

        pthread_mutex_lock(&mutex_planificacion);
        bool vigente = !proceso->finalizando && proceso->estado == READY_SUSP &&
                       proceso->memoria_suspendida && !proceso->dessuspension_en_curso;
        if (vigente) proceso->dessuspension_en_curso = true;
        pthread_mutex_unlock(&mutex_planificacion);
        if (!vigente) continue;

        bool restaurado = memoria_dessuspender_proceso(proceso->pid);
        bool requiere_escritura_stdin = false;
        uint32_t dir_logica = 0;
        uint32_t cantidad = 0;
        void* datos = NULL;

        pthread_mutex_lock(&mutex_planificacion);
        proceso->dessuspension_en_curso = false;
        pthread_cond_broadcast(&cond_estado_mediano);

        if (restaurado && !proceso->finalizando && proceso->estado == READY_SUSP) {
            proceso->memoria_suspendida = false;
            proceso->suspendido_desde_ms = 0;

            if (proceso->stdin_escritura_pendiente) {
                requiere_escritura_stdin = true;
                proceso->io_operacion_memoria_en_curso = true;
                dir_logica = proceso->io_direccion_logica;
                cantidad = proceso->stdin_cantidad_pendiente;
                datos = proceso->stdin_datos_pendientes;
            }
        }
        pthread_mutex_unlock(&mutex_planificacion);

        t_codigo_operacion escritura = MEMORIA_OK;
        if (restaurado && requiere_escritura_stdin) {
            escritura = memoria_escribir(
                proceso->pid, dir_logica, cantidad, datos);
        }

        bool movido = false;
        bool log_fin_io = false;
        t_estado_proceso origen = READY_SUSP;

        pthread_mutex_lock(&mutex_planificacion);
        if (requiere_escritura_stdin) {
            proceso->io_operacion_memoria_en_curso = false;
            pthread_cond_broadcast(&cond_estado_mediano);
        }

        if (restaurado && escritura == MEMORIA_OK &&
            !proceso->finalizando && proceso->estado == READY_SUSP) {
            if (requiere_escritura_stdin) {
                proceso->stdin_escritura_pendiente = false;
                free(proceso->stdin_datos_pendientes);
                proceso->stdin_datos_pendientes = NULL;
                proceso->stdin_cantidad_pendiente = 0;
                proceso->io_pendiente = false;
                proceso->io_enviada = false;
                proceso->io_tipo = IO_TIPO_INVALIDO;
                proceso->io_direccion_logica = 0;
                proceso->io_tamanio = 0;
                log_fin_io = true;
            }
            movido = mover_proceso_sin_lock(proceso, READY, &origen);
        }
        pthread_mutex_unlock(&mutex_planificacion);

        if (movido) {
            log_info(logger, "## (%u) Pasa del estado %s al estado READY",
                     proceso->pid, estado_a_string(origen));
            if (log_fin_io)
                log_info(logger, "## (%u) finalizó IO y pasa a READY", proceso->pid);
        } else if (restaurado && escritura != MEMORIA_OK) {
            if (escritura == SEGMENTATION_FAULT)
                finalizar_proceso_scheduler(
                    proceso, "Error: Segmentation Fault (SEG_FAULT)");
            else
                finalizar_proceso_scheduler(
                    proceso, "Error al escribir STDIN luego de des-suspender");
        }
    }

    list_destroy(candidatos);
    planificarCortoPlazo();
}