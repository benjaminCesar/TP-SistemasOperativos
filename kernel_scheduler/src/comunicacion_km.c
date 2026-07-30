#include "../include/comunicacion_km.h"
#include "../include/atencion_cpu.h"
#include "../include/planificacion_mediano.h"

#include <stdlib.h>
#include <unistd.h>

static pthread_t hilo_receptor_km;
static bool receptor_km_iniciado = false;
static bool km_conectado = false;
static bool km_esperando_respuesta = false;
static t_paquete* km_respuesta_pendiente = NULL;
static pthread_mutex_t mutex_km_respuesta = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond_km_respuesta = PTHREAD_COND_INITIALIZER;

static void* receptor_kernel_memory(void* _);
static bool procesar_notificacion_km(t_paquete* paquete);
static void marcar_km_desconectado(void);
static bool enviar_paquete_km(t_paquete* paquete);

bool iniciar_receptor_kernel_memory(void) {
    pthread_mutex_lock(&mutex_km_respuesta);
    if (receptor_km_iniciado) {
        pthread_mutex_unlock(&mutex_km_respuesta);
        return true;
    }
    km_conectado = true;
    receptor_km_iniciado = true;
    pthread_mutex_unlock(&mutex_km_respuesta);

    if (pthread_create(&hilo_receptor_km, NULL, receptor_kernel_memory, NULL) != 0) {
        pthread_mutex_lock(&mutex_km_respuesta);
        receptor_km_iniciado = false;
        km_conectado = false;
        pthread_mutex_unlock(&mutex_km_respuesta);
        return false;
    }
    return true;
}

void detener_receptor_kernel_memory(void) {
    pthread_mutex_lock(&mutex_km_respuesta);
    bool iniciado = receptor_km_iniciado;
    km_conectado = false;
    pthread_cond_broadcast(&cond_km_respuesta);
    pthread_mutex_unlock(&mutex_km_respuesta);

    if (!iniciado) return;

    if (km_cliente >= 0) shutdown(km_cliente, SHUT_RDWR);
    if (!pthread_equal(pthread_self(), hilo_receptor_km)) pthread_join(hilo_receptor_km, NULL);

    pthread_mutex_lock(&mutex_km_respuesta);
    receptor_km_iniciado = false;
    if (km_respuesta_pendiente != NULL) {
        paquete_destroy(km_respuesta_pendiente);
        km_respuesta_pendiente = NULL;
    }
    pthread_mutex_unlock(&mutex_km_respuesta);
}

static bool enviar_paquete_km(t_paquete* paquete) {
    pthread_mutex_lock(&mutex_km_envio);
    int enviados = paquete_send(paquete, km_cliente);
    pthread_mutex_unlock(&mutex_km_envio);
    return enviados > 0;
}

static void* receptor_kernel_memory(void* _) {
    (void) _;

    while (scheduler_activo) {
        t_paquete* paquete = paquete_recv(km_cliente);
        if (paquete == NULL) break;

        if (procesar_notificacion_km(paquete)) {
            paquete_destroy(paquete);
            continue;
        }

        pthread_mutex_lock(&mutex_km_respuesta);
        if (km_esperando_respuesta && km_respuesta_pendiente == NULL) {
            km_respuesta_pendiente = paquete;
            pthread_cond_broadcast(&cond_km_respuesta);
            paquete = NULL;
        }
        pthread_mutex_unlock(&mutex_km_respuesta);

        if (paquete != NULL) {
            log_warning(logger,
                        "Kernel Memory envió una respuesta inesperada: %d",
                        paquete->codigo_operacion);
            paquete_destroy(paquete);
        }
    }

    marcar_km_desconectado();
    return NULL;
}

static void marcar_km_desconectado(void) {
    pthread_mutex_lock(&mutex_km_respuesta);
    bool estaba_conectado = km_conectado;
    km_conectado = false;
    pthread_cond_broadcast(&cond_km_respuesta);
    pthread_mutex_unlock(&mutex_km_respuesta);

    if (estaba_conectado && scheduler_activo) {
        log_error(logger, "Kernel Memory se desconectó");
        finalizar_por_corrupcion();
    }
}

static bool procesar_notificacion_km(t_paquete* paquete) {
    switch (paquete->codigo_operacion) {
        case MEMORIA_AMPLIADA: {
            uint32_t total = 0;
            if (paquete->buffer->size >= sizeof(uint32_t))
                total = buffer_read_uint32(paquete->buffer);
            log_info(logger,
                     "Kernel Memory notificó memoria ampliada. Total disponible: %u bytes",
                     total);
            solicitar_planificacion_mediano();
            return true;
        }

        case MEMORIA_CORRUPTA:
            finalizar_por_corrupcion();
            return true;

        case COMPACTAR: {
            if (!desalojar_cpus_para_compactacion()) return true;

            t_paquete* iniciar = paquete_create(INICIAR_COMPACTACION, buffer_create(0));
            if (!enviar_paquete_km(iniciar)) {
                log_error(logger, "No se pudo autorizar la compactación a Kernel Memory");
                finalizar_por_corrupcion();
            }
            paquete_destroy(iniciar);
            return true;
        }

        case COMPACTACION_HECHA:
            pthread_mutex_lock(&mutex_planificacion);
            compactacion_en_curso = false;
            pthread_mutex_unlock(&mutex_planificacion);
            log_info(logger, "## Fin de compactación");
            solicitar_planificacion_mediano();
            planificarCortoPlazo();
            return true;

        default:
            return false;
    }
}

t_paquete* memoria_enviar_y_esperar(t_codigo_operacion codigo, t_buffer* buffer) {
    t_paquete* pedido = paquete_create(codigo, buffer);
    t_paquete* respuesta = NULL;

    /* Kernel Memory atiende al Scheduler secuencialmente. Mantener una sola
     * operación pendiente conserva ese contrato y simplifica el protocolo. */
    pthread_mutex_lock(&mutex_km);

    pthread_mutex_lock(&mutex_km_respuesta);
    if (!km_conectado || !scheduler_activo) {
        pthread_mutex_unlock(&mutex_km_respuesta);
        paquete_destroy(pedido);
        pthread_mutex_unlock(&mutex_km);
        return NULL;
    }
    km_esperando_respuesta = true;
    if (km_respuesta_pendiente != NULL) {
        paquete_destroy(km_respuesta_pendiente);
        km_respuesta_pendiente = NULL;
    }
    pthread_mutex_unlock(&mutex_km_respuesta);

    if (!enviar_paquete_km(pedido)) {
        log_error(logger,
                  "Se perdió la conexión con Kernel Memory al enviar la operación %d",
                  codigo);
        paquete_destroy(pedido);
        pthread_mutex_lock(&mutex_km_respuesta);
        km_esperando_respuesta = false;
        pthread_mutex_unlock(&mutex_km_respuesta);
        pthread_mutex_unlock(&mutex_km);
        marcar_km_desconectado();
        return NULL;
    }
    paquete_destroy(pedido);

    pthread_mutex_lock(&mutex_km_respuesta);
    while (scheduler_activo && km_conectado && km_respuesta_pendiente == NULL)
        pthread_cond_wait(&cond_km_respuesta, &mutex_km_respuesta);

    respuesta = km_respuesta_pendiente;
    km_respuesta_pendiente = NULL;
    km_esperando_respuesta = false;
    pthread_mutex_unlock(&mutex_km_respuesta);

    pthread_mutex_unlock(&mutex_km);
    return respuesta;
}

bool memoria_iniciar_proceso(uint32_t pid, const char* path) {
    t_iniciar_proceso* inicio = iniciar_proceso_create(pid, (char*) path);
    t_paquete* respuesta = memoria_enviar_y_esperar(
        INICIAR_PROCESO, iniciar_proceso_serializar(inicio));
    iniciar_proceso_destroy(inicio);

    if (respuesta == NULL) return false;
    bool ok = respuesta->codigo_operacion == MEMORIA_OK;
    if (!ok) log_error(logger, "Kernel Memory rechazó la creación del PID %u", pid);
    paquete_destroy(respuesta);
    return ok;
}

bool memoria_finalizar_proceso(uint32_t pid) {
    t_finalizar_proceso* fin = finalizar_proceso_create(pid);
    t_paquete* respuesta = memoria_enviar_y_esperar(
        FINALIZAR_PROCESO, finalizar_proceso_serializar(fin));
    finalizar_proceso_destroy(fin);

    if (respuesta == NULL) return false;
    bool ok = respuesta->codigo_operacion == MEMORIA_OK;
    paquete_destroy(respuesta);
    return ok;
}

t_codigo_operacion memoria_crear_segmento(uint32_t pid, uint32_t id_segmento,
                                           uint32_t tamanio) {
    t_crear_segmento* segmento = crear_segmento_create(pid, id_segmento, tamanio);
    t_paquete* respuesta = memoria_enviar_y_esperar(
        CREAR_SEGMENTO, crear_segmento_serializar(segmento));
    crear_segmento_destroy(segmento);

    if (respuesta == NULL) return MEMORIA_ERROR;
    t_codigo_operacion codigo = respuesta->codigo_operacion;
    paquete_destroy(respuesta);
    return codigo;
}

bool memoria_eliminar_segmento(uint32_t pid, uint32_t id_segmento) {
    t_eliminar_segmento* segmento = eliminar_segmento_create(pid, id_segmento);
    t_paquete* respuesta = memoria_enviar_y_esperar(
        ELIMINAR_SEGMENTO, eliminar_segmento_serializar(segmento));
    eliminar_segmento_destroy(segmento);

    if (respuesta == NULL) return false;
    bool ok = respuesta->codigo_operacion == MEMORIA_OK;
    paquete_destroy(respuesta);
    return ok;
}

bool memoria_suspender_proceso(uint32_t pid) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, pid);
    t_paquete* respuesta = memoria_enviar_y_esperar(SUSPENDER_PROCESO, buffer);
    if (respuesta == NULL) return false;
    bool ok = respuesta->codigo_operacion == MEMORIA_OK;
    paquete_destroy(respuesta);
    return ok;
}

bool memoria_dessuspender_proceso(uint32_t pid) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, pid);
    t_paquete* respuesta = memoria_enviar_y_esperar(DESSUSPENDER_PROCESO, buffer);
    if (respuesta == NULL) return false;
    bool ok = respuesta->codigo_operacion == MEMORIA_OK;
    paquete_destroy(respuesta);
    return ok;
}

uint32_t memoria_espacio_libre(bool* ok_out) {
    if (ok_out != NULL) *ok_out = false;
    t_paquete* respuesta = memoria_enviar_y_esperar(ESPACIO_LIBRE, buffer_create(0));
    if (respuesta == NULL) return 0;

    uint32_t espacio = 0;
    if (respuesta->codigo_operacion == MEMORIA_OK &&
        respuesta->buffer->size >= sizeof(uint32_t)) {
        espacio = buffer_read_uint32(respuesta->buffer);
        if (ok_out != NULL) *ok_out = true;
    }
    paquete_destroy(respuesta);
    return espacio;
}

t_codigo_operacion memoria_leer(uint32_t pid, uint32_t direccion_logica,
                                uint32_t tamanio, void** datos_out) {
    if (datos_out == NULL) return MEMORIA_ERROR;
    *datos_out = NULL;

    t_operacion_memoria* operacion =
        operacion_memoria_lectura_create(pid, direccion_logica, tamanio);
    t_paquete* respuesta = memoria_enviar_y_esperar(
        LEER_MEMORIA, operacion_memoria_lectura_serializar(operacion));
    operacion_memoria_destroy(operacion);

    if (respuesta == NULL) return MEMORIA_ERROR;

    t_codigo_operacion codigo = respuesta->codigo_operacion;
    if (codigo == MEMORIA_OK) {
        if (respuesta->buffer->size < tamanio) {
            log_error(logger,
                      "Kernel Memory devolvió %u bytes para una lectura de %u bytes del PID %u",
                      respuesta->buffer->size, tamanio, pid);
            codigo = MEMORIA_ERROR;
        } else {
            *datos_out = malloc(tamanio);
            buffer_read(respuesta->buffer, *datos_out, tamanio);
        }
    }

    paquete_destroy(respuesta);
    return codigo;
}

t_codigo_operacion memoria_escribir(uint32_t pid, uint32_t direccion_logica,
                                    uint32_t tamanio, const void* datos) {
    if (datos == NULL && tamanio > 0) return MEMORIA_ERROR;

    t_operacion_memoria* operacion = operacion_memoria_escritura_create(
        pid, direccion_logica, tamanio, (void*) datos);
    t_paquete* respuesta = memoria_enviar_y_esperar(
        ESCRIBIR_MEMORIA, operacion_memoria_escritura_serializar(operacion));
    operacion_memoria_destroy(operacion);

    if (respuesta == NULL) return MEMORIA_ERROR;
    t_codigo_operacion codigo = respuesta->codigo_operacion;
    paquete_destroy(respuesta);
    return codigo;
}
