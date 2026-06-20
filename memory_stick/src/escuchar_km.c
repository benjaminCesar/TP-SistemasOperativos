#include "../include/escuchar_km.h"

void* escuchar_km() {
    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(km_cliente, &paquete);
        switch (status) {
            case RECV_DESCONEXION:
                log_debug(logger, "KERNEL_MEMORY se desconectó. Finalizando escucha.");
                return NULL; // Salimos del hilo de escucha
            case RECV_ERROR:
                log_debug(logger, "Error al recibir paquete de KERNEL_MEMORY.");
                continue; // Volvemos a empezar el ciclo de escucha a pesar del error
            default:
                break; // Continuamos con el procesamiento del paquete recibido
        }

        switch (paquete->codigo_operacion) {
            case LEER_STICK: {
                t_leer_stick* req = leer_stick_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                char* datos = malloc(req->tamanio);
                pthread_mutex_lock(&mutex_memoria);
                usleep(config_ms.memory_delay * 1000);
                memcpy(datos, memoria + req->dir_fisica, req->tamanio);
                log_info(logger, "## Lectura de %u bytes", req->tamanio);
                pthread_mutex_unlock(&mutex_memoria);

                t_buffer* buffer = buffer_create(req->tamanio);
                buffer_add(buffer, datos, req->tamanio);
                t_paquete* paquete_response = paquete_create(MEMORIA_OK, buffer);
                paquete_send(paquete_response, km_cliente);
                paquete_destroy(paquete_response);

                free(datos);
                leer_stick_destroy(req);
                break;
            }

            case ESCRIBIR_STICK: {
                t_escribir_stick* req = escribir_stick_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                pthread_mutex_lock(&mutex_memoria);
                usleep(config_ms.memory_delay * 1000);
                memcpy(memoria + req->dir_fisica, req->datos, req->tamanio);
                log_info(logger, "## Escritura de %u bytes", req->tamanio);
                pthread_mutex_unlock(&mutex_memoria);

                t_buffer* buffer = buffer_create(0);
                t_paquete* paquete_response = paquete_create(MEMORIA_OK, buffer);
                paquete_send(paquete_response, km_cliente);
                paquete_destroy(paquete_response);

                escribir_stick_destroy(req);
                break;
            }

            default:
                log_debug(logger, "Codigo de operacion desconocido desde KM: %d", paquete->codigo_operacion);
                paquete_destroy(paquete);
                break;
        }

        paquete_destroy(paquete);
    }

    return NULL;
}