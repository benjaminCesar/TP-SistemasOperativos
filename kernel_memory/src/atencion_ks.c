#include "../include/atencion_ks.h"

static int enviar_a_scheduler(int fd_ks, t_paquete* paquete) {
    pthread_mutex_lock(&mutex_fd_kernel_scheduler);
    int resultado = paquete_send(paquete, fd_ks);
    pthread_mutex_unlock(&mutex_fd_kernel_scheduler);
    return resultado;
}

void atender_kernel_scheduler(int fd_ks) {
    uint8_t respuesta = 1;
    send(fd_ks, &respuesta, sizeof(uint8_t), 0);

    fd_kernel_scheduler = fd_ks;
    log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_ks);

    while(1) {
        t_paquete* paquete = paquete_recv(fd_ks);
        if(paquete == NULL) break;
        t_buffer* buffer;
        t_paquete* resp;

        switch (paquete->codigo_operacion) {
            
            case INICIAR_PROCESO: {
                t_iniciar_proceso* ip = iniciar_proceso_deserializar(paquete->buffer);
                uint32_t pid = ip->pid;
                char* path_completo = string_from_format("%s/%s", config_km.scripts_basepath, ip->path);
                iniciar_proceso_destroy(ip);
                paquete_destroy(paquete);

                int resultado = crear_proceso(pid, path_completo);
                free(path_completo);

                buffer = buffer_create(0);
                if (resultado == 0) {
                    resp = paquete_create(MEMORIA_OK, buffer);
                    log_info(logger, "## PID: %u - Proceso Creado", pid);
                } else {
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    log_error(logger, "## PID: %u - Proceso no ha podido crearse", pid);
                }
                enviar_a_scheduler(fd_ks, resp);
                paquete_destroy(resp);
                break;
            }

            case LEER_MEMORIA: {
                t_operacion_memoria* op = operacion_memoria_lectura_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                uint32_t pid = op->pid;
                uint32_t dir_logica = op->dir_logica;
                uint32_t tamanio = op->tamanio;
                uint32_t dir_fisica;
                operacion_memoria_destroy(op);

                int resultado = mmu_traducir(pid, dir_logica, tamanio, &dir_fisica);

                if (resultado == -2) {
                    buffer = buffer_create(0);
                    resp = paquete_create(SEGMENTATION_FAULT, buffer);
                    enviar_a_scheduler(fd_ks, resp);
                    paquete_destroy(resp);
                    break;
                } else if (resultado == -1) {
                    buffer = buffer_create(0);
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    enviar_a_scheduler(fd_ks, resp);
                    paquete_destroy(resp);
                    break;
                }

                log_info(logger, "## PID: %u - Lectura - Dir. Física: %u - Tamaño: %u", pid, dir_fisica, tamanio);

                // Leer del stick
                void* datos = leer_de_stick(dir_fisica, tamanio);

                if (datos == NULL) {
                    resp = paquete_create(MEMORIA_ERROR, buffer_create(0));
                    enviar_a_scheduler(fd_ks, resp);
                    paquete_destroy(resp);
                    break;
                }

                // Responder al Scheduler con los datos
                buffer = buffer_create(tamanio);
                buffer_add(buffer, datos, tamanio);
                resp = paquete_create(MEMORIA_OK, buffer);
                enviar_a_scheduler(fd_ks, resp);
                paquete_destroy(resp);
                free(datos);
                break;
            }

            case ESCRIBIR_MEMORIA: {
                t_operacion_memoria* op = operacion_memoria_escritura_deserializar(paquete->buffer);
                paquete_destroy(paquete);

                uint32_t pid = op->pid;
                uint32_t dir_logica = op->dir_logica;
                uint32_t tamanio = op->tamanio;
                void* datos = tamanio > 0 ? malloc(tamanio) : calloc(1, 1);
                if (datos == NULL) {
                    operacion_memoria_destroy(op);
                    resp = paquete_create(MEMORIA_ERROR, buffer_create(0));
                    enviar_a_scheduler(fd_ks, resp);
                    paquete_destroy(resp);
                    break;
                }
                if (tamanio > 0) memcpy(datos, op->datos, tamanio);
                uint32_t dir_fisica;
                operacion_memoria_destroy(op);

                int resultado = mmu_traducir(pid, dir_logica, tamanio, &dir_fisica);

                if (resultado == -2) {
                    free(datos);
                    buffer = buffer_create(0);
                    resp = paquete_create(SEGMENTATION_FAULT, buffer);
                    enviar_a_scheduler(fd_ks, resp);
                    paquete_destroy(resp);
                    break;
                } else if (resultado == -1) {
                    free(datos);
                    buffer = buffer_create(0);
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    enviar_a_scheduler(fd_ks, resp);
                    paquete_destroy(resp);
                    break;
                } 

                log_info(logger, "## PID: %u - Escritura - Dir. Física: %u - Tamaño: %u", pid, dir_fisica, tamanio);
                
                int escritura = escribir_en_stick(dir_fisica, tamanio, datos);
                free(datos);

                // Responder al scheduler según el resultado real de la escritura.
                buffer = buffer_create(0);
                resp = paquete_create(escritura == 0 ? MEMORIA_OK : MEMORIA_ERROR, buffer);
                enviar_a_scheduler(fd_ks, resp);
                paquete_destroy(resp);
                break;
            }

			case ESPACIO_LIBRE: { 
				// Mock Check 2
				paquete_destroy(paquete);
				t_respuesta_espacio_libre* rel = malloc(sizeof(t_respuesta_espacio_libre));
				rel->espacio_libre = espacio_libre_total();
				buffer = respuesta_espacio_libre_serializar(rel);
				respuesta_espacio_libre_destroy(rel);
				resp = paquete_create(MEMORIA_OK, buffer);
				enviar_a_scheduler(fd_ks, resp);
				paquete_destroy(resp);
				break;
			}

            case CREAR_SEGMENTO: {
                t_crear_segmento* cs = crear_segmento_deserializar(paquete->buffer);
                uint32_t pid = cs->pid;
                uint32_t id_segmento = cs->id_segmento;
                uint32_t tamanio = cs->tamanio;
                crear_segmento_destroy(cs);
                paquete_destroy(paquete);

                buffer = buffer_create(0);
                if (espacio_libre_total() < tamanio) {
                    // No hay espacio total suficiente
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    enviar_a_scheduler(fd_ks, resp);
                    paquete_destroy(resp);
                    break;
                }

                uint32_t base_encontrada;
                if (!buscar_hueco_para_tamanio(tamanio, &base_encontrada)) {
                    /* buscar_hueco_para_tamanio ya intentó el protocolo de
                     * compactación. Si aun así no encontró hueco, la operación
                     * falla y debe cerrarse con una respuesta definitiva. */
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    enviar_a_scheduler(fd_ks, resp);
                    paquete_destroy(resp);
                    break;
                }

                // Crear segmento con la base del hueco
                int creado = crear_segmento_en(pid, id_segmento, tamanio, base_encontrada);

                resp = paquete_create(creado == 0 ? MEMORIA_OK : MEMORIA_ERROR, buffer);
                enviar_a_scheduler(fd_ks, resp);
                paquete_destroy(resp);
                break;
            }

            case ELIMINAR_SEGMENTO: {
                t_eliminar_segmento* es = eliminar_segmento_deserializar(paquete->buffer);
                uint32_t pid = es->pid;
                uint32_t id_segmento = es->id_segmento;
                eliminar_segmento_destroy(es);
                paquete_destroy(paquete);

                int resultado = eliminar_segmento(pid, id_segmento);

                buffer = buffer_create(0);
                if(resultado == 0){
                    resp = paquete_create(MEMORIA_OK, buffer);
                    log_info(logger, "## PID: %u - Segmento: %u eliminado", pid, id_segmento);
                } else {
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    log_info(logger, "## PID: %u - Segmento: %u no ha podido eliminarse", pid, id_segmento);
                }   
                enviar_a_scheduler(fd_ks, resp);
                paquete_destroy(resp);
                break;
            }

            case SUSPENDER_PROCESO: {
                uint32_t pid = buffer_read_uint32(paquete->buffer);
                paquete_destroy(paquete);

                log_info(logger, "## Suspendiendo proceso PID: %u", pid);
                int resultado = suspender_proceso(pid);

                 buffer = buffer_create(0);
                if(resultado == 0){
                    resp = paquete_create(MEMORIA_OK, buffer);
                    log_info(logger, "## PID: %u - Proceso suspendido", pid);
                } else {
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    log_info(logger, "## PID: %u - Proceso no ha podido suspenderse", pid);
                }   
                enviar_a_scheduler(fd_ks, resp);
                paquete_destroy(resp);
                break;
            }

            case DESSUSPENDER_PROCESO: {
                uint32_t pid = buffer_read_uint32(paquete->buffer);
                paquete_destroy(paquete);;

                log_info(logger, "## Des-suspendiendo proceso PID: %u", pid);
                int resultado = dessuspender_proceso(pid);

                 buffer = buffer_create(0);
                if(resultado == 0){
                    resp = paquete_create(MEMORIA_OK, buffer);
                    log_info(logger, "## PID: %u - Proceso des-suspendido", pid);
                } else {
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    log_info(logger, "## PID: %u - Proceso no ha podido des-suspenderse", pid);
                }   
                enviar_a_scheduler(fd_ks, resp);
                paquete_destroy(resp);
                break;
            }

            case FINALIZAR_PROCESO: {
                t_finalizar_proceso* fp = finalizar_proceso_deserializar(paquete->buffer);
                uint32_t pid = fp->pid;
                finalizar_proceso_destroy(fp);
                paquete_destroy(paquete);

                int resultado = finalizar_proceso(pid);
                buffer = buffer_create(0);
                if (resultado == 0) {
                    resp = paquete_create(MEMORIA_OK, buffer);
                    log_info(logger, "## PID: %u - Proceso Finalizado", pid);
                } else {
                    resp = paquete_create(MEMORIA_ERROR, buffer);
                    log_error(logger, "## PID: %u - Proceso no ha podido finalizarse", pid);
                }
                enviar_a_scheduler(fd_ks, resp);
                paquete_destroy(resp);
                break;
            }

            default:
                log_warning(logger, "[MEMORIA-KERNEL] Operación desconocida: %d", paquete->codigo_operacion);
                paquete_destroy(paquete);
                break;
        }
    }

    if (fd_kernel_scheduler == fd_ks) fd_kernel_scheduler = -1;
}