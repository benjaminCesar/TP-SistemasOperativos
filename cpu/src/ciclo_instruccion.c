#include "../include/ciclo_instruccion.h"

void ciclo_instruccion() {
	while (1) {
		fetch();
        
        pthread_mutex_lock(&cpu_estado->mutex);
        log_info(logger, "## PID: %u - FETCH - Program Counter: %d", cpu_estado->pid_actual, cpu_estado->contexto_pendiente->PC);
		pthread_mutex_unlock(&cpu_estado->mutex);
        
        sem_wait(&cpu_estado->sem_recepcion_instruccion);
		t_instruccion* instruccion = decode();
		EjecutadorInstruccion execute = execute_factory(instruccion->codigo_instruccion);
		t_resultado_execute* resultado = execute != NULL
			? execute(instruccion)
			: resultado_execute_create(RES_SEG_FAULT, false);

		// Se suma 1 al PC si no fue modificado
		if (!resultado->modifico_pc) {
			pthread_mutex_lock(&cpu_estado->mutex);
			cpu_estado->contexto_pendiente->PC += 1;
			pthread_mutex_unlock(&cpu_estado->mutex);
		}

		// Interrupciones internas CPU (SYSCALL y SEG_FAULT)
		if (resultado->tipo == RES_SYSCALL) {
			
			pthread_mutex_lock(&cpu_estado->mutex);
			enviar_contexto_a_kernel_memory(cpu_estado->contexto_pendiente);
			pthread_mutex_unlock(&cpu_estado->mutex);
			
			estado_cpu_reset(cpu_estado);
			if (instruccion->requiere_traduccion) {
				sobreescribir_argumentos_instruccion(instruccion, resultado->direccion_fisica, resultado->tamanio);
			}
			enviar_syscall_a_kernel_scheduler(instruccion);

			resultado_execute_destroy(resultado);
			instruccion_destroy(instruccion);
			break;
		} else if (resultado->tipo == RES_SEG_FAULT) {
			
			pthread_mutex_lock(&cpu_estado->mutex);
			enviar_contexto_a_kernel_memory(cpu_estado->contexto_pendiente);
			pthread_mutex_unlock(&cpu_estado->mutex);
			
			estado_cpu_reset(cpu_estado);
			enviar_proceso_a_kernel_scheduler(instruccion->pid, SEG_FAULT);

			resultado_execute_destroy(resultado);
			instruccion_destroy(instruccion);
			break;
		}
		resultado_execute_destroy(resultado);
		
		uint32_t pid = instruccion->pid;
		instruccion_destroy(instruccion);
		
		// Interrupciones externas CPU (las que recibe de KERNEL_SCHEDULER)
		
		if (check_interrupt()) {
			pthread_mutex_lock(&cpu_estado->mutex);
			t_codigo_interrupcion codigo = cpu_estado->interrupcion_pendiente->codigo;
			enviar_contexto_a_kernel_memory(cpu_estado->contexto_pendiente);
			pthread_mutex_unlock(&cpu_estado->mutex);

			estado_cpu_reset(cpu_estado);
			enviar_proceso_a_kernel_scheduler(pid, codigo);
			break;
		}

		pthread_mutex_lock(&cpu_estado->mutex);
		instruccion_a_interpretar_destroy(cpu_estado->instruccion_pendiente);
		cpu_estado->instruccion_pendiente = NULL;
		pthread_mutex_unlock(&cpu_estado->mutex);
	}
}

// Se pide la instruccion a KERNEL_MEMORY
void fetch() {	
    pthread_mutex_lock(&cpu_estado->mutex);
	t_peticion_instruccion* peticion_instruccion = peticion_instruccion_create(cpu_estado->pid_actual, cpu_estado->contexto_pendiente->PC);
    pthread_mutex_unlock(&cpu_estado->mutex);
    
    t_paquete* paquete = paquete_create(PETICION_INSTRUCCION, peticion_instruccion_serializar(peticion_instruccion));
	paquete_send(paquete, km_cliente);
	paquete_destroy(paquete);
	peticion_instruccion_destroy(peticion_instruccion);
}

// El retorno debe ser liberado con instruccion_destroy
t_instruccion* decode() {
	pthread_mutex_lock(&cpu_estado->mutex);
    char** a_interpretar = string_split(cpu_estado->instruccion_pendiente->instruccion, " ");
	uint32_t pid_copia = cpu_estado->pid_actual;
    pthread_mutex_unlock(&cpu_estado->mutex);

	t_codigo_instruccion codigo_instruccion = obtener_codigo_instruccion(a_interpretar[0]);
	t_list* argumentos = list_create();
	for (int i = 1; a_interpretar[i] != NULL; i++) {
		list_add(argumentos, a_interpretar[i]);
	}
 
	t_instruccion* instruccion = instruccion_create(pid_copia, codigo_instruccion, argumentos);
	
	/* Los argumentos apuntan a elementos de a_interpretar. instruccion_create
	 * ya realizó strdup(), por lo que la lista auxiliar no es dueña de esos
	 * strings; string_array_destroy los libera una sola vez. */
	list_destroy(argumentos);
	string_array_destroy(a_interpretar);
	return instruccion;	
}

t_codigo_instruccion obtener_codigo_instruccion(char* str_codigo_instruccion) {
    t_codigo_instruccion codigo_instruccion = -1; // Valor inválido para detectar códigos de instrucción desconocidos
	if (strcmp(str_codigo_instruccion, "NOOP") == 0) {
		codigo_instruccion = NOOP;
	}
	if (strcmp(str_codigo_instruccion, "SET") == 0) {
		codigo_instruccion = SET;
	}
	if (strcmp(str_codigo_instruccion, "MOV_IN") == 0) {
		codigo_instruccion = MOV_IN;
	}
	if (strcmp(str_codigo_instruccion, "MOV_OUT") == 0) {
		codigo_instruccion = MOV_OUT;
	}
	if (strcmp(str_codigo_instruccion, "SUM") == 0) {
		codigo_instruccion = SUM;
	}
	if (strcmp(str_codigo_instruccion, "SUB") == 0) {
		codigo_instruccion = SUB;
	}
	if (strcmp(str_codigo_instruccion, "JNZ") == 0) {
		codigo_instruccion = JNZ;
	}
	if (strcmp(str_codigo_instruccion, "COPY_MEM") == 0) {
		codigo_instruccion = COPY_MEM;
	}
	/* --- SYSCALLS --- */
	if (strcmp(str_codigo_instruccion, "MUTEX_CREATE") == 0) {
		codigo_instruccion = MUTEX_CREATE;
	}
	if (strcmp(str_codigo_instruccion, "MUTEX_LOCK") == 0) {
		codigo_instruccion = MUTEX_LOCK;
	}
	if (strcmp(str_codigo_instruccion, "MUTEX_UNLOCK") == 0) {
		codigo_instruccion = MUTEX_UNLOCK;
	}
	if (strcmp(str_codigo_instruccion, "MEM_ALLOC") == 0) {
		codigo_instruccion = MEM_ALLOC;
	}
	if (strcmp(str_codigo_instruccion, "MEM_FREE") == 0) {
		codigo_instruccion = MEM_FREE;
	}
	if (strcmp(str_codigo_instruccion, "SLEEP") == 0) {
		codigo_instruccion = SLEEP;
	}
	if (strcmp(str_codigo_instruccion, "STDOUT") == 0) {
		codigo_instruccion = STDOUT;
	}
	if (strcmp(str_codigo_instruccion, "STDIN") == 0) {
		codigo_instruccion = STDIN;
	}
	if (strcmp(str_codigo_instruccion, "INIT_PROC") == 0) {
		codigo_instruccion = INIT_PROC;
	}
	if (strcmp(str_codigo_instruccion, "EXIT") == 0) {
		codigo_instruccion = EXIT;
	}
    return codigo_instruccion;
}

EjecutadorInstruccion execute_factory(t_codigo_instruccion codigo_instruccion) {
	switch (codigo_instruccion) {
		case NOOP:
			return execute_noop;
		case SET:
			return execute_set;
		case MOV_IN:
			return execute_mov_in;
		case MOV_OUT:
			return execute_mov_out;
		case SUM:
			return execute_sum;
		case SUB:
			return execute_sub;
		case JNZ:
			return execute_jnz;
		case COPY_MEM:
			return execute_copy_mem;
		/* --- SYSCALLS --- */
		case MUTEX_CREATE:
			return execute_mutex_create;
        case MUTEX_LOCK:
			return execute_mutex_lock;
		case MUTEX_UNLOCK:
			return execute_mutex_unlock;
		case MEM_ALLOC:
			return execute_mem_alloc;
		case MEM_FREE:
			return execute_mem_free;
		case SLEEP:
			return execute_sleep;
		case STDOUT:
			return execute_stdout;
		case STDIN:
			return execute_stdin;
		case INIT_PROC:
			return execute_init_proc;
		case EXIT:
			return execute_exit;
        default:
            log_error(logger, "Codigo de instruccion desconocido: %d", codigo_instruccion);
            return NULL;
	}
}

void enviar_contexto_a_kernel_memory(t_contexto_ejecucion* contexto) {
	t_buffer* buffer = contexto_ejecucion_serializar(contexto);
	t_paquete* paquete = paquete_create(GUARDAR_CONTEXTO, buffer);
	int enviados = paquete_send(paquete, km_cliente);
	paquete_destroy(paquete);

    if (enviados <= 0) {
        log_error(logger, "PID: %u - No se pudo guardar el contexto en Kernel Memory", contexto->pid);
        return;
    }

    /* El Scheduler puede volver a despachar este PID inmediatamente. Esperar
     * la confirmación evita que la próxima CPU lea un contexto viejo. */
    sem_wait(&cpu_estado->sem_contexto_guardado);
}

void sobreescribir_argumentos_instruccion(t_instruccion* instruccion, uint32_t direccion_logica, uint32_t tamanio) {
	/* Para STDIN/STDOUT este valor es la dirección lógica ya validada por
	 * la MMU. Kernel Memory vuelve a traducirla al ejecutar la operación. */
	char* str_direccion_logica = string_itoa((int)direccion_logica);
	char* str_tamanio = string_itoa((int)tamanio);

	list_replace_and_destroy_element(instruccion->argumentos, 0, str_direccion_logica, free);
	list_replace_and_destroy_element(instruccion->argumentos, 1, str_tamanio, free);
}

void enviar_syscall_a_kernel_scheduler(t_instruccion* instruccion) {
    t_buffer* buffer = instruccion_serializar(instruccion);
    t_paquete* paquete = paquete_create(SYSCALL, buffer);
    paquete_send(paquete, ks_cliente);
    paquete_destroy(paquete);
}

void enviar_proceso_a_kernel_scheduler(uint32_t pid, t_codigo_interrupcion codigo) {
	t_interrupcion* interrupcion = NULL;
	t_buffer* buffer = NULL;
	t_paquete* paquete = NULL;

	switch (codigo) {
		case SEG_FAULT:
			log_debug(logger, "PID: %u - Enviando a KERNEL_SCHEDULER interrupcion por SEG_FAULT", pid);
			interrupcion = interrupcion_create(pid, codigo, "Error: Segmentation Fault (SEG_FAULT)");
			buffer = interrupcion_serializar(interrupcion);
			break;

		case FIN_QUANTUM:
			log_debug(logger, "PID: %u - Enviando a KERNEL_SCHEDULER interrupcion por FIN_QUANTUM", pid);
			interrupcion = interrupcion_create(pid, codigo, "Desalojo por fin de quantum (FIN_QUANTUM)");
			buffer = interrupcion_serializar(interrupcion);
			break;

		case DESALOJO_PRIORIDAD:
			log_debug(logger, "PID: %u - Enviando a KERNEL_SCHEDULER interrupcion por DESALOJO_PRIORIDAD", pid);
			interrupcion = interrupcion_create(pid, codigo, "Desalojo por prioridad (DESALOJO_PRIORIDAD)");
			buffer = interrupcion_serializar(interrupcion);
			break;

		case DESALOJO_COMPACTACION:
			log_debug(logger, "PID: %u - Enviando a KERNEL_SCHEDULER interrupcion por DESALOJO_COMPACTACION", pid);
			interrupcion = interrupcion_create(pid, codigo, "Desalojo por compactacion de memoria (DESALOJO_COMPACTACION)");
			buffer = interrupcion_serializar(interrupcion);
			break;

		default:
			log_error(logger, "PID: %u - Interrupcion con codigo desconocido: %d. No se envia a KERNEL_SCHEDULER", pid, codigo);
			break;
	}

	if(buffer != NULL) {
		paquete = paquete_create(INTERRUPCION, buffer);
		paquete_send(paquete, ks_cliente);
		paquete_destroy(paquete);
		interrupcion_destroy(interrupcion);
	}
}

bool check_interrupt() {
	pthread_mutex_lock(&cpu_estado->mutex);
	bool hay_interrupcion = cpu_estado->hay_interrupcion;
	pthread_mutex_unlock(&cpu_estado->mutex);
	return hay_interrupcion;
}
