#include "../include/atencion_cpu.h"

static bool rango_valido(uint32_t direccion, uint32_t tamanio) {
    return direccion <= ms_tamanio && tamanio <= ms_tamanio - direccion;
}

void atender_cpu(int fd_cpu) {
    uint8_t respuesta = 1;
    if (send(fd_cpu, &respuesta, sizeof(uint8_t), MSG_NOSIGNAL) <= 0) return;

    t_paquete* registro = paquete_recv(fd_cpu);
    if (registro == NULL || registro->codigo_operacion != REGISTRAR_CPU ||
        registro->buffer->size < sizeof(uint32_t)) {
        log_error(logger, "CPU no se registró correctamente en Memory Stick");
        paquete_destroy(registro);
        return;
    }

    int id_cpu = (int) buffer_read_uint32(registro->buffer);
    paquete_destroy(registro);
    log_info(logger, "## CPU %d Conectada", id_cpu);

    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(fd_cpu, &paquete);
        if (status == RECV_DESCONEXION) {
            log_debug(logger, "CPU %d se desconectó", id_cpu);
            return;
        }
        if (status == RECV_ERROR) {
            log_error(logger, "Error recibiendo paquete de CPU %d", id_cpu);
            return;
        }

        switch (paquete->codigo_operacion) {
            case MS_REQUEST_LECTURA: {
                ms_request_read* request = request_read_deserializar(paquete->buffer);
                bool valido = request != NULL &&
                              rango_valido(request->direccion_fisica_local,
                                           request->tamanio_a_leer_local);

                char* datos = valido && request->tamanio_a_leer_local > 0
                    ? malloc(request->tamanio_a_leer_local)
                    : NULL;
                if (valido && request->tamanio_a_leer_local > 0 && datos == NULL)
                    valido = false;

                if (valido) {
                    pthread_mutex_lock(&mutex_memoria);
                    usleep((useconds_t) config_ms.memory_delay * 1000);
                    if (request->tamanio_a_leer_local > 0) {
                        memcpy(datos,
                               memoria + request->direccion_fisica_local,
                               request->tamanio_a_leer_local);
                    }
                    pthread_mutex_unlock(&mutex_memoria);
                    log_info(logger, "## Lectura de %u bytes",
                             request->tamanio_a_leer_local);
                } else {
                    log_error(logger, "Lectura fuera de rango: dir=%u tam=%u memoria=%u",
                              request ? request->direccion_fisica_local : 0,
                              request ? request->tamanio_a_leer_local : 0,
                              ms_tamanio);
                }

                ms_response_read* response = response_read_create(
                    datos, valido ? request->tamanio_a_leer_local : 0);
                t_paquete* salida = paquete_create(MS_RESPONSE_LECTURA,
                                                   response_read_serializar(response));
                paquete_send(salida, fd_cpu);
                paquete_destroy(salida);
                response_read_destroy(response);
                free(datos);
                request_read_destroy(request);
                break;
            }

            case MS_REQUEST_ESCRITURA: {
                ms_request_write* request = request_write_deserializar(paquete->buffer);
                bool valido = request != NULL &&
                              rango_valido(request->direccion_fisica_local,
                                           request->tamanio_a_escribir_local);

                if (valido) {
                    pthread_mutex_lock(&mutex_memoria);
                    usleep((useconds_t) config_ms.memory_delay * 1000);
                    if (request->tamanio_a_escribir_local > 0) {
                        memcpy(memoria + request->direccion_fisica_local,
                               request->datos_a_escribir,
                               request->tamanio_a_escribir_local);
                    }
                    pthread_mutex_unlock(&mutex_memoria);
                    log_info(logger, "## Escritura de %u bytes",
                             request->tamanio_a_escribir_local);
                } else {
                    log_error(logger, "Escritura fuera de rango: dir=%u tam=%u memoria=%u",
                              request ? request->direccion_fisica_local : 0,
                              request ? request->tamanio_a_escribir_local : 0,
                              ms_tamanio);
                }

                ms_response_write* response = response_write_create(valido ? 0 : 1);
                t_paquete* salida = paquete_create(MS_RESPONSE_ESCRITURA,
                                                   response_write_serializar(response));
                paquete_send(salida, fd_cpu);
                paquete_destroy(salida);
                response_write_destroy(response);
                request_write_destroy(request);
                break;
            }

            default:
                log_warning(logger, "Código de operación desconocido desde CPU: %d",
                            paquete->codigo_operacion);
                break;
        }

        paquete_destroy(paquete);
    }
}
