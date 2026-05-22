#include "../include/memoria_cpu.h"

void* atender_peticiones_cpu(void* args) {
    int fd_cpu = *(int*)args;
    free(args);

    while (1) {
        t_paquete* paquete = paquete_recv(fd_cpu);
        if (paquete == NULL) break;

        t_buffer* buffer;
        t_paquete* respuesta;
        uint32_t pid;
        t_proceso* proceso;

        switch (paquete->codigo_operacion) {

            case PETICION_INSTRUCCION: {
                pid = buffer_read_uint32(paquete->buffer);
                uint32_t pc  = buffer_read_uint32(paquete->buffer);
                paquete_destroy(paquete);

                proceso = buscar_proceso_por_pid(pid);

                if (proceso == NULL) {
                    buffer = buffer_create(0);
                    respuesta = paquete_create(NOT_INSTRUCCIONES, buffer);
                    paquete_send(respuesta, fd_cpu);
                    paquete_destroy(respuesta);
                    break;
                }

                char* instruccion = obtener_instruccion(proceso->path_instrucciones, pc);

                if (instruccion == NULL) {
                    buffer = buffer_create(0);
                    respuesta = paquete_create(NOT_INSTRUCCIONES, buffer);
                    paquete_send(respuesta, fd_cpu);
                    paquete_destroy(respuesta);
                    break;
                }

                log_info(logger, "## PID: %u - Obtener instrucción: %u - Instrucción: %s", pid, pc, instruccion);
                uint32_t len = strlen(instruccion);
                buffer = buffer_create(sizeof(uint32_t) + len);
                buffer_add_string(buffer, len, instruccion);
                respuesta = paquete_create(RECEPCION_INSTRUCCION, buffer);
                paquete_send(respuesta, fd_cpu);
                paquete_destroy(respuesta);
                free(instruccion);
                break;
            }   

            case PETICION_CONTEXTO:{
                pid = buffer_read_uint32(paquete->buffer);
                paquete_destroy(paquete);
                
                proceso = buscar_proceso_por_pid(pid);

                if (proceso == NULL) {
                    buffer = buffer_create(0);
                    respuesta = paquete_create(NOT_CONTEXTO, buffer);
                    paquete_send(respuesta, fd_cpu);
                    paquete_destroy(respuesta);
                    break;
                }

                //TODO Check 3 - Mandar también la tabla de segmentos asociada al proceso

                uint32_t tam = sizeof(uint32_t)  // PC
                                + sizeof(uint8_t)   // AX
                                + sizeof(uint8_t)   // BX
                                + sizeof(uint8_t)   // CX
                                + sizeof(uint8_t)   // DX
                                + sizeof(uint32_t)  // EAX
                                + sizeof(uint32_t)  // EBX
                                + sizeof(uint32_t)  // ECX
                                + sizeof(uint32_t)  // EDX
                                + sizeof(uint32_t)  // SI
                                + sizeof(uint32_t); // DI

                buffer = buffer_create(tam);
                buffer_add_uint32(buffer, proceso->PC);
                buffer_add_uint8(buffer, proceso->AX);
                buffer_add_uint8(buffer, proceso->BX);
                buffer_add_uint8(buffer, proceso->CX);
                buffer_add_uint8(buffer, proceso->DX);
                buffer_add_uint32(buffer, proceso->EAX);
                buffer_add_uint32(buffer, proceso->EBX);
                buffer_add_uint32(buffer, proceso->ECX);
                buffer_add_uint32(buffer, proceso->EDX);
                buffer_add_uint32(buffer, proceso->SI);
                buffer_add_uint32(buffer, proceso->DI);

                respuesta = paquete_create(RECEPCION_CONTEXTO, buffer);
                paquete_send(respuesta, fd_cpu);
                paquete_destroy(respuesta);
                log_debug(logger, "## PID: %u - Contexto enviado a CPU", pid);
                break;
            }

            case GUARDAR_CONTEXTO:{
                pid = buffer_read_uint32(paquete->buffer);

                proceso = buscar_proceso_por_pid(pid);
                if (proceso == NULL) {
                    paquete_destroy(paquete);
                    break;
                }

                //TODO Check 3 - Recibir también la tabla de segmentos asociada al proceso

                proceso->PC  = buffer_read_uint32(paquete->buffer);
                proceso->AX  = buffer_read_uint8(paquete->buffer);
                proceso->BX  = buffer_read_uint8(paquete->buffer);
                proceso->CX  = buffer_read_uint8(paquete->buffer);
                proceso->DX  = buffer_read_uint8(paquete->buffer);
                proceso->EAX = buffer_read_uint32(paquete->buffer);
                proceso->EBX = buffer_read_uint32(paquete->buffer);
                proceso->ECX = buffer_read_uint32(paquete->buffer);
                proceso->EDX = buffer_read_uint32(paquete->buffer);
                proceso->SI  = buffer_read_uint32(paquete->buffer);
                proceso->DI  = buffer_read_uint32(paquete->buffer);
                paquete_destroy(paquete);

                buffer = buffer_create(0);
                respuesta = paquete_create(MEMORIA_OK, buffer);
                paquete_send(respuesta, fd_cpu);
                paquete_destroy(respuesta);
                log_debug(logger, "## PID: %u - Contexto guardado", pid);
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