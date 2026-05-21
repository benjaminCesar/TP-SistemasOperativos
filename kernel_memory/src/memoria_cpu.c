// #include "../include/memoria_cpu.h"

// void *atender_memoria_cpu(void *arg)
// {
//     int fd_cpu = *(int *)arg;
//     free(arg);

//     while (1)
//     {
//         op_code cod_op = recibir_operacion(fd_cpu);

//         if (cod_op == -1)
//         {
//             log_info(memoria_logger, "CPU desconectada (fd: %d), cerrando conexión", fd_cpu);
//             break;
//         }

//         usleep(retardo_memoria * 1000);

//         switch (cod_op)
//         {
//         case PETICION_INSTRUCCION:
//         {
//             int pid = recibir_entero(fd_cpu, memoria_logger);
//             int pc = recibir_entero(fd_cpu, memoria_logger);

//             log_info(memoria_logger, "[MEMORIA-CPU] Petición de instrucción para PID: %d, PC: %d", pid, pc);

//             char *instruccion = obtener_instruccion(pid, pc);

//             if (instruccion != NULL)
//             {
//                 enviar_operacion(fd_cpu, RECEPCION_INSTRUCCION);
//                 enviar_string(fd_cpu, memoria_logger, instruccion);
//             }
//             else
//             {
//                 enviar_operacion(fd_cpu, NOT_INSTRUCCIONES);
//             }

//             break;
//         }

//         // Nuevo caso para manejar la petición de lectura de una página completa
//         case PETICION_READ_PAGINA_COMPLETA: {
//             int pid = recibir_entero(fd_cpu, memoria_logger);
//             uint32_t nro_frame = (uint32_t)recibir_entero(fd_cpu, memoria_logger);
        
//             char *contenido_pagina = leer_pagina_completa(pid, nro_frame);
//             if (!contenido_pagina) {
//                 enviar_operacion(fd_cpu, MEMORIA_ERROR);
//                 break;
//             }
        
//             enviar_operacion(fd_cpu, MEMORIA_OK);
//             send(fd_cpu, contenido_pagina, tam_pagina, 0);
//             free(contenido_pagina);
//             break;
//         }
        
//         case PETICION_READ_MEMORY: {
//             int pid            = recibir_entero(fd_cpu, memoria_logger);
//             uint32_t dirFisica = (uint32_t)recibir_entero(fd_cpu, memoria_logger);
//             uint32_t tamanio   = (uint32_t)recibir_entero(fd_cpu, memoria_logger);

//             char *contenido = leer_memoria(pid, dirFisica, tamanio);
//             if (!contenido) {
//                 enviar_operacion(fd_cpu, MEMORIA_ERROR);
//                 break;
//             }
        
//             enviar_operacion(fd_cpu, RESPUESTA_READ_MEMORY);
//             ssize_t sent = send(fd_cpu, contenido, tamanio, 0);

//             if (sent != (ssize_t)tamanio) {
//                 log_error(memoria_logger, "ERROR al enviar datos de lectura: %zd de %u bytes", sent, tamanio);
//             }
//             free(contenido);
//             log_debug(memoria_logger, "[MEMORIA-CPU] Lectura de memoria exitosa para PID: %d, Dirección: %u, Tamaño: %u", pid, dirFisica, tamanio);
//             break;
//         }

//         // Para cuando la caché necesita escribir una página completa
//         case PETICION_WRITE_PAGINA_COMPLETA: {
//             int pid = recibir_entero(fd_cpu, memoria_logger);
//             uint32_t dirFisica = (uint32_t)recibir_entero(fd_cpu, memoria_logger);
            
//             char *datos_pagina = malloc(tam_pagina);
//             ssize_t rec = recv(fd_cpu, datos_pagina, tam_pagina, MSG_WAITALL);

//             if (rec == tam_pagina) {
//                 // Llama a la función que escribe una página completa
//                 escribir_pagina_completa(pid, dirFisica, datos_pagina);
//                 log_debug(memoria_logger, "[MEMORIA-CPU] Escritura de página completa exitosa para PID: %d, Dirección: %u", pid, dirFisica);
//                 enviar_operacion(fd_cpu, ESCRITURA_OK);
//             } else {
//                 log_error(memoria_logger, "Error en recv para WRITE_PAGINA, se esperaban %d bytes y se recibieron %zd", tam_pagina, rec);
//                 enviar_operacion(fd_cpu, MEMORIA_ERROR);
//             }
//             free(datos_pagina);
//             break;
//         }

//         // CASO NUEVO: Para cuando la CPU escribe con la caché deshabilitada
//         case PETICION_WRITE_MEMORY: {
//             int pid = recibir_entero(fd_cpu, memoria_logger);
//             uint32_t dirFisica = (uint32_t)recibir_entero(fd_cpu, memoria_logger);
//             uint32_t tamanio = (uint32_t)recibir_entero(fd_cpu, memoria_logger);

//             char* datos = malloc(tamanio);
//             ssize_t rec = recv(fd_cpu, datos, tamanio, MSG_WAITALL);

//             if (rec == (ssize_t)tamanio) {
//                 // Llama a la nueva función para escrituras de tamaño variable
//                 escribir_memoria(pid, dirFisica, datos, tamanio); 
//                 log_debug(memoria_logger, "[MEMORIA-CPU] Escritura puntual exitosa para PID: %d, Dirección: %u, Tamaño: %u", pid, dirFisica, tamanio);
//                 enviar_operacion(fd_cpu, ESCRITURA_OK);
//             } else {
//                 log_error(memoria_logger, "Error en recv para PETICION_WRITE_MEMORY, se esperaban %u bytes y se recibieron %zd", tamanio, rec);
//                 enviar_operacion(fd_cpu, MEMORIA_ERROR);
//             }
//             free(datos);
//             break;
//         }
                
            
//         case PETICION_OBTENER_MARCO:
//         {
//             int pid = recibir_entero(fd_cpu, memoria_logger);
//             uint32_t nro_pagina = (uint32_t)recibir_entero(fd_cpu, memoria_logger);

//             if (pid == -1 || nro_pagina == (uint32_t)-1)
//             {
//                 log_error(memoria_logger, "[MEMORIA-CPU] Error recibiendo PID o página para PETICION_OBTENER_MARCO (fd: %d)", fd_cpu);
//                 enviar_operacion(fd_cpu, MEMORIA_ERROR);
//                 break;
//             }

//             log_debug(memoria_logger, "[MEMORIA-CPU] Se recibio petición de marco para PID: %d, Página: %u", pid, nro_pagina);
//             int nro_frame = obtener_marco_para_pagina(pid, nro_pagina);

//             if (nro_frame >= 0)
//             {
//                 enviar_operacion(fd_cpu, RESPUESTA_MARCO);
//                 enviar_entero(fd_cpu, memoria_logger, nro_frame);
//                 log_info(memoria_logger, "[MEMORIA] PID %d - Página %u - Marco %d enviado a CPU", pid, nro_pagina, nro_frame);
//             }
//             else
//             {
//                 enviar_operacion(fd_cpu, MEMORIA_ERROR);
//                 log_warning(memoria_logger, "[MEMORIA] PID %d - Error al obtener marco para página %u", pid, nro_pagina);
//             }

//             break;
//         }

//         case CONFIGS_COMPARTIDA_CPU_MEMORIA:
//         {
//             enviar_config_a_cpu(fd_cpu);
//             log_info(memoria_logger, "[MEMORIA] Config enviada a CPU (fd: %d)", fd_cpu);
//             break;
//         }

//         default:
//             log_warning(memoria_logger, "Operación desconocida desde CPU (fd: %d, cod_op: %d)", fd_cpu, cod_op);
//             break;
//         }
//     }

//     close(fd_cpu);
//     return NULL;
// }