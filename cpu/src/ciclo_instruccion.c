#include "../include/ciclo_instruccion.h"

void ciclo_instruccion() {
	while (1) {
		fetch();
        
        pthread_mutex_lock(&cpu_estado->mutex);
        log_info(logger, "PID:%d - FETCH - Program Counter:%d", cpu_estado->pid_actual, cpu_estado->contexto_pendiente->PC);
		pthread_mutex_unlock(&cpu_estado->mutex);
        
        sem_wait(&cpu_estado->sem_recepcion_instruccion);
		t_instruccion* instruccion = decode();
		EjecutadorInstruccion execute = execute_factory(instruccion->codigo_instruccion);	
		execute(instruccion);
		check_interrupt(); // Debe romper el while del ciclo_instruccion en caso de que haya alguna interrupcion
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
    pthread_mutex_unlock(&cpu_estado->mutex);

	t_codigo_instruccion codigo_instruccion = obtener_codigo_instruccion(a_interpretar[0]);
	t_list* argumentos = list_create();
	for (int i = 1; a_interpretar[i] != NULL; i++) {
		list_add(argumentos, a_interpretar[i]);
	}

    pthread_mutex_lock(&cpu_estado->mutex);    
	t_instruccion* instruccion = instruccion_create(cpu_estado->pid_actual, codigo_instruccion, argumentos);
    pthread_mutex_unlock(&cpu_estado->mutex); 
	
	list_destroy_and_destroy_elements(argumentos, free);
	string_array_destroy(a_interpretar);
	return instruccion;	
}

t_codigo_instruccion obtener_codigo_instruccion(char* str_codigo_instruccion) {
    t_codigo_instruccion codigo_instruccion;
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