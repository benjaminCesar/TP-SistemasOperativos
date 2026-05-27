#include "../include/atencion_ks.h"

void atender_kernel_scheduler(int fd_ks) {
    uint8_t respuesta = 1;
    send(fd_ks, &respuesta, sizeof(uint8_t), 0);
    
    log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_ks);

    while(1) {
        t_paquete* paquete = paquete_recv(fd_ks);
        if(paquete == NULL) break;
        t_buffer* buffer;
        t_paquete* resp;

        switch (paquete->codigo_operacion) {
            
            case INICIAR_PROCESO: {
                t_iniciar_proceso* ip = iniciar_proceso_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                char* path_completo = string_from_format("%s/%s", config_km.scripts_basepath, ip->path);
                crear_proceso(ip->pid, path_completo);
                free(path_completo);
                iniciar_proceso_destroy(ip);

                // buffer = buffer_create(0);
                // if (resultado == 0) {
                //     resp = paquete_create(MEMORIA_OK, buffer);
                //     paquete_send(resp, fd_ks);
                //     log_info(logger, "## PID: %u - Proceso Creado", ip->pid);
                // } else {
                //     resp = paquete_create(MEMORIA_ERROR, buffer);
                //     paquete_send(resp, fd_ks);
                //     log_error(logger, "## PID: %u - Proceso no ha podido crearse", ip->pid);
                // }
                paquete_destroy(resp);
                break;
            }

            case LEER_MEMORIA: {
                t_operacion_memoria* op = operacion_memoria_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                log_info(logger, "## PID: %u - Lectura - Dir. Física: %u - Tamaño: %u", op->pid, op->dir_logica, op->tamanio);
                operacion_memoria_destroy(op);
                // TODO Check 3
                buffer = buffer_create(0);
                resp = paquete_create(MEMORIA_OK, buffer);
                paquete_send(resp, fd_ks);
                paquete_destroy(resp);
                break;
            }

            case ESCRIBIR_MEMORIA: {
                t_operacion_memoria* op = operacion_memoria_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                log_info(logger, "## PID: %u - Escritura - Dir. Física: %u - Tamaño: %u", op->pid, op->dir_logica, op->tamanio);
                operacion_memoria_destroy(op);
                // TODO Check 3
                buffer = buffer_create(0);
                resp = paquete_create(MEMORIA_OK, buffer);
                paquete_send(resp, fd_ks);
                paquete_destroy(resp);
                break;
            }

			case ESPACIO_LIBRE: { 
				// Mock Check 2
				paquete_destroy(paquete);
				t_respuesta_espacio_libre* rel = malloc(sizeof(t_respuesta_espacio_libre));
				rel->espacio_libre = tamanio_memoria_total;
				buffer = respuesta_espacio_libre_serializar(rel);
				respuesta_espacio_libre_destroy(rel);
				resp = paquete_create(MEMORIA_OK, buffer);
				paquete_send(resp, fd_ks);
				paquete_destroy(resp);
				break;
			}

            // case ESPACIO_LIBRE: {
            //     paquete_destroy(paquete);
            //     // Mock Check 2
            //     buffer = buffer_create(sizeof(uint32_t));
            //     buffer_add_uint32(buffer, tamanio_memoria_total);
            //     resp = paquete_create(MEMORIA_OK, buffer);
            //     paquete_send(resp, fd_ks);
            //     paquete_destroy(resp);
            //     break;
            // }

            // case CREAR_SEGMENTO: {
            //     t_crear_segmento* cs = crear_segmento_deserializar(paquete->buffer);
            //     paquete_destroy(paquete);

            //     // TODO Check 3
            //     crear_segmento_destroy(cs);
            //     buffer = buffer_create(0);
            //     resp = paquete_create(MEMORIA_OK, buffer);
            //     paquete_send(resp, fd_ks);
            //     paquete_destroy(resp);
            //     break;
            // }

            case FINALIZAR_PROCESO: {
                t_finalizar_proceso* fp = finalizar_proceso_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                buffer = buffer_create(0);
                finalizar_proceso(fp->pid);
                // if (resultado == 0) {
                //     resp = paquete_create(MEMORIA_OK, buffer);
                //     paquete_send(resp, fd_ks);
                //     log_info(logger, "## PID: %u - Proceso Finalizado", fp->pid);
                // } else {
                //     resp = paquete_create(MEMORIA_ERROR, buffer);
                //     paquete_send(resp, fd_ks);
                //     log_error(logger, "## PID: %u - Proceso no ha podido finalizarse", fp->pid);
                // }
                finalizar_proceso_destroy(fp);
                paquete_destroy(resp);
                break;
            }

            default:
                log_warning(logger, "[MEMORIA-KERNEL] Operación desconocida: %d", paquete->codigo_operacion);
                paquete_destroy(paquete);
                break;
        }
    }
}