#include "../include/escuchar_km.h"

static bool rango_valido(uint32_t direccion, uint32_t tamanio) {
    return direccion <= ms_tamanio && tamanio <= ms_tamanio - direccion;
}

void* escuchar_km(void* arg) {
    (void) arg;

    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(km_cliente, &paquete);
        if (status == RECV_DESCONEXION) {
            log_warning(logger, "Kernel Memory se desconectó");
            return NULL;
        }
        if (status == RECV_ERROR) {
            log_error(logger, "Error al recibir paquete de Kernel Memory");
            return NULL;
        }

        switch (paquete->codigo_operacion) {
            case LEER_STICK: {
                t_leer_stick* req = leer_stick_deserializar(paquete->buffer);
                bool valido = req != NULL && rango_valido(req->dir_fisica, req->tamanio);
                void* datos = valido && req->tamanio > 0 ? malloc(req->tamanio) : NULL;
                if (valido && req->tamanio > 0 && datos == NULL) valido = false;

                if (valido) {
                    pthread_mutex_lock(&mutex_memoria);
                    usleep((useconds_t) config_ms.memory_delay * 1000);
                    if (req->tamanio > 0)
                        memcpy(datos, memoria + req->dir_fisica, req->tamanio);
                    pthread_mutex_unlock(&mutex_memoria);
                    log_info(logger, "## Lectura de %u bytes", req->tamanio);
                }

                t_paquete* respuesta = NULL;
                if (valido) {
                    t_buffer* buffer = buffer_create(req->tamanio);
                    if (req->tamanio > 0) buffer_add(buffer, datos, req->tamanio);
                    respuesta = paquete_create(MEMORIA_OK, buffer);
                } else {
                    log_error(logger, "Lectura de Kernel Memory fuera de rango");
                    respuesta = paquete_create(MEMORIA_ERROR, buffer_create(0));
                }
                paquete_send(respuesta, km_cliente);
                paquete_destroy(respuesta);
                free(datos);
                leer_stick_destroy(req);
                break;
            }

            case ESCRIBIR_STICK: {
                t_escribir_stick* req = escribir_stick_deserializar(paquete->buffer);
                bool valido = req != NULL && rango_valido(req->dir_fisica, req->tamanio);

                if (valido) {
                    pthread_mutex_lock(&mutex_memoria);
                    usleep((useconds_t) config_ms.memory_delay * 1000);
                    if (req->tamanio > 0)
                        memcpy(memoria + req->dir_fisica, req->datos, req->tamanio);
                    pthread_mutex_unlock(&mutex_memoria);
                    log_info(logger, "## Escritura de %u bytes", req->tamanio);
                } else {
                    log_error(logger, "Escritura de Kernel Memory fuera de rango");
                }

                t_paquete* respuesta = paquete_create(
                    valido ? MEMORIA_OK : MEMORIA_ERROR, buffer_create(0));
                paquete_send(respuesta, km_cliente);
                paquete_destroy(respuesta);
                escribir_stick_destroy(req);
                break;
            }

            default:
                log_warning(logger, "Código de operación desconocido desde KM: %d",
                            paquete->codigo_operacion);
                break;
        }

        paquete_destroy(paquete);
    }
}
