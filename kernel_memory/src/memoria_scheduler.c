#include "../include/memoria_scheduler.h"

void *atender_memoria_scheduler(void *args){
    int fd_kernel = *(int *)args;
    free(args);

    while(1){
    t_paquete* paquete = paquete_recv(fd_kernel);
    if(paquete == NULL){
        log_warning(logger, "Scheduler desconectado - FD: %d", fd_kernel);
        break;
    } 
    
    t_buffer* buffer;
    t_paquete* respuesta;
    int resultado;

    switch (paquete->codigo_operacion){

        case INICIAR_PROCESO:{
            uint32_t pid;
            uint32_t len_path;
            char* path;
            
            buffer_read(paquete->buffer, &pid, sizeof(uint32_t));
            path = buffer_read_string(paquete->buffer, &len_path);
            paquete_destroy(paquete);
            
            char* path_completo = string_from_format("%s/%s", config_km.scripts_basepath, path);
            free(path);
            
            resultado = crear_proceso(pid, path_completo);
            free(path_completo);
            buffer = buffer_create(0);

            if(resultado == 0){
                respuesta = paquete_create(MEMORIA_OK, buffer);
                paquete_send(respuesta, fd_kernel);
                log_info(logger, "## PID: %u - Proceso Creado", pid);
                paquete_destroy(respuesta);

            } else {
                respuesta = paquete_create(MEMORIA_ERROR, buffer);
                paquete_send(respuesta, fd_kernel);
                log_error(logger, "## PID: %u - Proceso no ha podido crearse", pid);
                paquete_destroy(respuesta);
            }
            
            break;
        }

        case LEER_MEMORIA: {
            uint32_t pid, dir_logica, tamanio;
            buffer_read(paquete->buffer, &pid, sizeof(uint32_t));
            buffer_read(paquete->buffer, &dir_logica, sizeof(uint32_t));
            buffer_read(paquete->buffer, &tamanio, sizeof(uint32_t));
            paquete_destroy(paquete);
    
            log_info(logger, "## PID: %u - Lectura - Dir. Física: %u - Tamaño: %u", pid, dir_logica, tamanio);
            // TODO Check 3: Traducir dirección lógica → física (MMU)
            // Determinar en qué stick cae esa dirección
            // Mandar el pedido al stick correspondiente via su fd en lista_sticks
            // Recibir la respuesta y devolvérsela al Scheduler

            buffer = buffer_create(0);
            respuesta = paquete_create(MEMORIA_OK, buffer);
            paquete_send(respuesta, fd_kernel);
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
            // TODO Check 3: Traducir dirección lógica → física (MMU)
            // Determinar en qué stick cae esa dirección
            // Mandar el pedido al stick correspondiente via su fd en lista_sticks
            // Recibir la respuesta y devolvérsela al Scheduler

            buffer = buffer_create(0);
            respuesta = paquete_create(MEMORIA_OK, buffer);
            paquete_send(respuesta, fd_kernel);
            paquete_destroy(respuesta);
            break;
        }

        case ESPACIO_LIBRE: {
            paquete_destroy(paquete);
            // Mock Check 2: Siempre hay espacio
            // TODO Check 3: Verificar espacio
            buffer = buffer_create(sizeof(uint32_t));
            buffer_add_uint32(buffer, tamanio_memoria_total);
            respuesta = paquete_create(MEMORIA_OK, buffer);
            paquete_send(respuesta, fd_kernel);
            paquete_destroy(respuesta);
            break;
        }

        case CREAR_SEGMENTO: {
            uint32_t pid, id_segmento, tamanio;
            buffer_read(paquete->buffer, &pid, sizeof(uint32_t));
            buffer_read(paquete->buffer, &id_segmento, sizeof(uint32_t));
            buffer_read(paquete->buffer, &tamanio, sizeof(uint32_t));
            paquete_destroy(paquete);

            // TODO Check 3: Crear segmento real
            buffer = buffer_create(0);
            respuesta = paquete_create(MEMORIA_OK, buffer);
            paquete_send(respuesta, fd_kernel);
            paquete_destroy(respuesta);
            break;
        } 

        case FINALIZAR_PROCESO: {
            uint32_t pid;
            buffer_read(paquete->buffer, &pid, sizeof(uint32_t));
            paquete_destroy(paquete);
            
            buffer = buffer_create(0);
            resultado = finalizar_proceso(pid);

            if(resultado == 0){
                respuesta = paquete_create(MEMORIA_OK, buffer);
                paquete_send(respuesta, fd_kernel);
                log_info(logger, "## PID: %u - Proceso Finalizado", pid);
                paquete_destroy(respuesta);
            
            } else {
                respuesta = paquete_create(MEMORIA_ERROR, buffer);
                paquete_send(respuesta, fd_kernel);
                log_error(logger, "## PID: %u - Proceso no ha podido finalizarse", pid);
                paquete_destroy(respuesta);
            }

            break;
        }

//     case DUMPEAR_PROCESO:
//     {
//         // Recibir PID del proceso a dumpear
//         int pid = recibir_entero(fd_kernel, memoria_logger);
//         log_debug(memoria_logger, "[MEMORIA-KERNEL] Recibio DUMP_MEMORY para PID: %d", pid);

//         resultado = memory_dump(pid);

//         if (resultado == 0)
//         {
//             // Notificar a kernel en caso de éxito
//             enviar_operacion(fd_kernel, DUMP_MEMORY_OK);
//         }
//         else
//         {
//             // Notificar a kernel en caso de error
//             enviar_operacion(fd_kernel, DUMP_MEMORY_ERROR);
//             log_debug(memoria_logger, "[MEMORIA-KERNEL] Se realizo DUMP_MEMORY correctamente");
//         }
//         break;
//     }

//     case SUSPENDER_PROCESO:
//     {
//         pid = recibir_entero(fd_kernel, memoria_logger);
//         log_info(memoria_logger, "[MEMORIA] Recibido pedido de suspensión para PID: %d", pid);

//         resultado = suspender_proceso(pid);

//         if (resultado == 0)
//         {
//             enviar_operacion(fd_kernel, MEMORIA_OK);
//             log_debug(memoria_logger, "[MEMORIA] Proceso PID %d suspendido exitosamente", pid);
//         }
//         else
//         {
//             enviar_operacion(fd_kernel, MEMORIA_ERROR);
//             log_error(memoria_logger, "[MEMORIA] Error al suspender proceso PID %d", pid);
//         }
//         break;
//     }

//     case DESSUSPENDER_PROCESO:
//     {
//         pid = recibir_entero(fd_kernel, memoria_logger);
//         log_info(memoria_logger, "[MEMORIA] Recibido pedido de des-suspensión para PID: %d", pid);

//         resultado = des_suspender_proceso(pid);

//         if (resultado == 0)
//         {
//             enviar_operacion(fd_kernel, MEMORIA_OK);
//             log_debug(memoria_logger, "[MEMORIA] Proceso PID %d des-suspendido exitosamente", pid);
//         }
//         else if (resultado == -2)
//         {
//             log_warning(memoria_logger, "[MEMORIA - KERNEL] Proceso No des-suspendido - PID: %d, Páginas insuficientes", pid);
//             enviar_operacion(fd_kernel, PAGINAS_INSUFICIENTES);
//         }
//         else
//         {
//             enviar_operacion(fd_kernel, MEMORIA_ERROR);
//             log_error(memoria_logger, "[MEMORIA] Error al des-suspender proceso PID %d", pid);
//         }
//         break;
//     }

//     case FINALIZAR_PROGRAMA:
//         log_warning(memoria_logger, "[MEMORIA-KERNEL] Se recibio FINALIZAR_PROGRAMA desde Kernel. Terminando programa...");
//         liberar_conexion(fd_kernel);
//         terminar_programa();
//         exit(EXIT_SUCCESS);
//         break;

        default:
            log_warning(logger, "[MEMORIA-KERNEL] Operación desconocida de Kernel: %d", paquete->codigo_operacion);
            break;
        }

    }
    liberar_conexion(fd_kernel);
    return NULL;
}