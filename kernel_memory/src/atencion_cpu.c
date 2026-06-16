#include "../include/atencion_cpu.h"

void atender_cpu(int fd_cpu) {
	uint8_t respuesta = 1;
	send(fd_cpu, &respuesta, sizeof(uint8_t), 0);

	// Esperar segundo paquete con el ID
    t_paquete* paquete = paquete_recv(fd_cpu);
    if (paquete == NULL) return;

    if (paquete->codigo_operacion != REGISTRAR_CPU) {
        log_error(logger, "CPU mandó código inesperado: %d", paquete->codigo_operacion);
        paquete_destroy(paquete);
        return;
    }

    int cpu_id = buffer_read_uint32(paquete->buffer);
    paquete_destroy(paquete);

    log_info(logger, "## CPU %d Conectada", cpu_id);

    t_cpu* cpu = malloc(sizeof(t_cpu));
    cpu->fd = fd_cpu;
    cpu->id = cpu_id;
    agregar_a_lista(lista_cpus, cpu);

	// Ciclo escucha
	while(1) {
		t_paquete* paquete = paquete_recv(fd_cpu);
        if (paquete == NULL) {
            // CPU desconectada — sacarla de lista_cpus
            int posicion = buscar_posicion_cpu_por_fd(fd_cpu);
            t_cpu* cpu = sacar_de_lista(lista_cpus, posicion);
            free(cpu);
            break;
        }
        
        uint32_t pid, PC = 0;
        t_proceso* proceso = NULL;
        t_buffer* buffer = NULL;
        
		switch (paquete->codigo_operacion) {
			case PETICION_INSTRUCCION: {
                t_peticion_instruccion* peticion_instruccion = peticion_instruccion_deserializar(paquete->buffer);
                pid = peticion_instruccion->pid;
                PC = peticion_instruccion->PC;
                peticion_instruccion_destroy(peticion_instruccion);
                paquete_destroy(paquete);
        
                proceso = buscar_proceso_por_pid(pid);

                // if (proceso == NULL) {
                //     buffer = buffer_create(0);
                //     respuesta = paquete_create(NOT_INSTRUCCIONES, buffer);
                //     paquete_send(respuesta, fd_cpu);
                //     paquete_destroy(respuesta);
                //     break;
                // }

                char* instruccion = obtener_instruccion(proceso->path_instrucciones, PC);

                // if (instruccion == NULL) {
                //     buffer = buffer_create(0);
                //     respuesta = paquete_create(NOT_INSTRUCCIONES, buffer);
                //     paquete_send(respuesta, fd_cpu);
                //     paquete_destroy(respuesta);
                //     break;
                // }

                log_info(logger, "## PID: %u - Obtener instrucción: %u - Instrucción: %s", pid, PC, instruccion);

                // Delay antes de responder 
                usleep(config_km.instrucion_delay * 1000);
                
                t_instruccion_a_interpretar* respuesta_instruccion = instruccion_a_interpretar_create(instruccion);
                buffer = instruccion_a_interpretar_serializar(respuesta_instruccion); 
                t_paquete* paquete_respuesta_instruccion = paquete_create(INSTRUCCION_A_INTERPRETAR, buffer);
                paquete_send(paquete_respuesta_instruccion, fd_cpu);
                paquete_destroy(paquete_respuesta_instruccion);
                instruccion_a_interpretar_destroy(respuesta_instruccion);
                break;
            }   

            case PETICION_CONTEXTO:{
				t_peticion_contexto* peticion_contexto = peticion_contexto_deserializar(paquete->buffer);
                pid = peticion_contexto->pid;
				peticion_contexto_destroy(peticion_contexto);
                paquete_destroy(paquete);
                
                proceso = buscar_proceso_por_pid(pid);

                // if (proceso == NULL) {
                //     buffer = buffer_create(0);
                //     respuesta = paquete_create(NOT_CONTEXTO, buffer);
                //     paquete_send(respuesta, fd_cpu);
                //     paquete_destroy(respuesta);
                //     break;
                // }
                
                buffer = contexto_ejecucion_serializar(proceso->contexto_ejecucion);
                t_paquete* paquete_respuesta_contexto = paquete_create(CONTEXTO_EJECUCION, buffer);
                paquete_send(paquete_respuesta_contexto, fd_cpu);
                paquete_destroy(paquete_respuesta_contexto);
                log_debug(logger, "## PID: %u - Contexto enviado a CPU", pid);
                break;
            }

            case GUARDAR_CONTEXTO:{
                t_contexto_ejecucion* contexto_ejecucion = contexto_ejecucion_deserializar(paquete->buffer);
                
                pid = contexto_ejecucion->pid;
                
                proceso = buscar_proceso_por_pid(pid);
                if (proceso == NULL) {
                    paquete_destroy(paquete);
                    break;
                }

                contexto_ejecucion_actualizar(proceso->contexto_ejecucion, contexto_ejecucion);
                
                contexto_ejecucion_destroy(contexto_ejecucion);

                paquete_destroy(paquete);
				
                log_debug(logger, "## PID: %u - Contexto guardado", pid);
                break;
            }

            default:
                log_warning(logger, "Operación desconocida desde CPU (fd: %d, cod_op: %d)", fd_cpu, paquete->codigo_operacion);
                paquete_destroy(paquete);
                break;
        } 

		paquete_destroy(paquete);
	}
}
