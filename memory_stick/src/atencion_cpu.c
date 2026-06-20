#include "../include/atencion_cpu.h"

void atender_cpu(int fd_cpu) {
    uint8_t respuesta = 1;
	int id_cpu = 0;
    send(fd_cpu, &respuesta, sizeof(uint8_t), 0);

    // recibimos ID CPU
	recv(fd_cpu, &id_cpu, sizeof(id_cpu), MSG_WAITALL);
    log_info(logger, "## CPU %d Conectada", id_cpu);

    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(fd_cpu, &paquete);

        switch (status) {
            case RECV_DESCONEXION:
                log_debug(logger, "CPU %d se desconectó.", fd_cpu);
                return;
            case RECV_ERROR:
                log_debug(logger, "Error al recibir paquete de CPU %d.", fd_cpu);
                continue;
            default:
                break;
        }

        switch (paquete->codigo_operacion) {

            case MS_REQUEST_LECTURA: {
                ms_request_read* request = request_read_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                usleep(config_ms.memory_delay * 1000);

                char* datos = malloc(request->tamanio_a_leer_local);
				pthread_mutex_lock(&mutex_memoria);
                memcpy(datos, memoria + request->direccion_fisica_local, request->tamanio_a_leer_local);
				pthread_mutex_unlock(&mutex_memoria);
                log_info(logger, "## Lectura de %u bytes", request->tamanio_a_leer_local);

                ms_response_read* response = response_read_create(datos, request->tamanio_a_leer_local);
                t_buffer* buffer = response_read_serializar(response);
                t_paquete* paquete_response = paquete_create(MS_RESPONSE_LECTURA, buffer);
                paquete_send(paquete_response, fd_cpu);
                paquete_destroy(paquete_response);
                response_read_destroy(response);
                free(datos);
                request_read_destroy(request);
                break;
            }

            case MS_REQUEST_ESCRITURA: {
                ms_request_write* request = request_write_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                usleep(config_ms.memory_delay * 1000);

                pthread_mutex_lock(&mutex_memoria);
                memcpy(memoria + request->direccion_fisica_local, request->datos_a_escribir, request->tamanio_a_escribir_local);
                pthread_mutex_unlock(&mutex_memoria);

                log_info(logger, "## Escritura de %u bytes", request->tamanio_a_escribir_local);

                ms_response_write* response = response_write_create(0);
                t_buffer* buffer = response_write_serializar(response);
                t_paquete* paquete_response = paquete_create(MS_RESPONSE_ESCRITURA, buffer);
                paquete_send(paquete_response, fd_cpu);
                paquete_destroy(paquete_response);
                response_write_destroy(response);
                request_write_destroy(request);
                break;
            }

            default:
                log_warning(logger, "Codigo de operacion desconocido: %d", paquete->codigo_operacion);
                paquete_destroy(paquete);
                break;
        }
    }
}