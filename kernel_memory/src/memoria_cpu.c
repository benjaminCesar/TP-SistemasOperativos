#include "../include/memoria_cpu.h"

void* atender_peticiones_cpu(void* args) {
    int fd_cpu = *(int*)args;
    free(args);

    while (1) {
        t_paquete* paquete = paquete_recv(fd_cpu);
        if (paquete == NULL) break;

        switch (paquete->codigo_operacion) {

            case PETICION_INSTRUCCION: {
                uint32_t pid = buffer_read_uint32(paquete->buffer);
                uint32_t pc  = buffer_read_uint32(paquete->buffer);
                paquete_destroy(paquete);

                t_proceso* proceso = buscar_proceso_por_pid(pid);

                if (proceso == NULL) {
                    t_buffer* buffer = buffer_create(0);
                    t_paquete* respuesta = paquete_create(NOT_INSTRUCCIONES, buffer);
                    paquete_send(respuesta, fd_cpu);
                    paquete_destroy(respuesta);
                    break;
                }

                char* instruccion = obtener_instruccion(proceso->path_instrucciones, pc);

                if (instruccion == NULL) {
                    t_buffer* buffer = buffer_create(0);
                    t_paquete* respuesta = paquete_create(NOT_INSTRUCCIONES, buffer);
                    paquete_send(respuesta, fd_cpu);
                    paquete_destroy(respuesta);
                    break;
                }

                log_info(logger, "## PID: %u - Obtener instrucción: %u - Instrucción: %s", pid, pc, instruccion);
                uint32_t len = strlen(instruccion);
                t_buffer* buffer = buffer_create(sizeof(uint32_t) + len);
                buffer_add_string(buffer, len, instruccion);
                t_paquete* respuesta = paquete_create(RECEPCION_INSTRUCCION, buffer);
                paquete_send(respuesta, fd_cpu);
                paquete_destroy(respuesta);
                free(instruccion);
                break;
            }

            case ESPACIO_LIBRE: {
                paquete_destroy(paquete);
                t_buffer* buffer = buffer_create(sizeof(uint32_t));
                buffer_add_uint32(buffer, tamanio_memoria_total);
                t_paquete* respuesta = paquete_create(MEMORIA_OK, buffer);
                paquete_send(respuesta, fd_cpu);
                paquete_destroy(respuesta);
                break;
            }       

            case LEER_MEMORIA: {
                uint32_t pid, dir_logica, tamanio;
                buffer_read(paquete->buffer, &pid, sizeof(uint32_t));
                buffer_read(paquete->buffer, &dir_logica, sizeof(uint32_t));
                buffer_read(paquete->buffer, &tamanio, sizeof(uint32_t));
                paquete_destroy(paquete);
    
                log_info(logger, "## PID: %u - Lectura - Dir. Física: %u - Tamaño: %u", pid, dir_logica, tamanio);
                // TODO Check 3: traducción dirección lógica → física y lectura real
                t_buffer* buffer = buffer_create(0);
                t_paquete* respuesta = paquete_create(MEMORIA_OK, buffer);
                paquete_send(respuesta, fd_cpu);
                paquete_destroy(respuesta);
                break;
            }

            case ESCRIBIR_MEMORIA: {
                uint32_t pid, dir_logica, tamanio;
                buffer_read(paquete->buffer, &pid, sizeof(uint32_t));
                buffer_read(paquete->buffer, &dir_logica, sizeof(uint32_t));
                buffer_read(paquete->buffer, &tamanio, sizeof(uint32_t));
                paquete_destroy(paquete);
                
                log_info(logger, "## PID: %u - Escritura - Dir. Física: %u - Tamaño: %u", pid, dir_logica, tamanio);
                // TODO Check 3: traducción dirección lógica → física y escritura real
                t_buffer* buffer = buffer_create(0);
                t_paquete* respuesta = paquete_create(MEMORIA_OK, buffer);
                paquete_send(respuesta, fd_cpu);
                paquete_destroy(respuesta);
                break;
            }

        default:
            log_warning(logger, "Operación desconocida desde CPU (fd: %d, cod_op: %d)", fd_cpu, paquete->codigo_operacion);
            paquete_destroy(paquete);
            break;
        } 
    }

    close(fd_cpu);
    return NULL;
}