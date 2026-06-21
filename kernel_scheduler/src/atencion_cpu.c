#include "../include/atencion_cpu.h"
#include <unistd.h>


void atender_cpu(int fd_cpu) {
	uint8_t respuesta = 1;
	send(fd_cpu, &respuesta, sizeof(uint8_t), 0);

	// TODO recibir ID CPU
	log_info(logger, "## CPU-%d Conectada",fd_cpu); 

	// Ciclo escucha
	while(1) {
		t_paquete* paquete = paquete_recv(fd_cpu);
		if(paquete == NULL) break;

		switch (paquete->codigo_operacion) {
			// inicio nuevo proceso
			case SYSCALL:
                log_info(logger, "## Recibiendo SYSCALL de CPU-%d",fd_cpu); 
				t_buffer* buffer = paquete_deserializar(paquete->buffer);
				int pidProx = obtener_mayor_pid_todos_procesos() + 1;
                int prioridad = 0; // TODO viene de las CPU
                t_process *nuevoP = crear_proceso_nuevo(pidProx,prioridad,CPU);
                encolar(NEW, nuevoP); 
				paquete_destroy(paquete);
                free(nuevoP);
                break;
			case INTERRUPCION:
                log_info(logger, "## Recibiendo INTERRUPCION de CPU-%d",fd_cpu); 
				
				paquete_destroy(paquete);
                break;
			default:
				log_warning(logger, "## Operacion desconocida de CPU-%d",fd_cpu);
				break;
		}
		
		paquete_destroy(paquete);

        // TODO el como
        planificarLargoPlazo();
	}
}


// Se encargará de gestionar las transiciones entre los estados READY y EXEC.
// Se selecciona primero el tipo de algoritmo.
void planificarCortoPlazo(char** planAlg){
	
    if (string_equals_ignore_case(planAlg, "FIFO")){
        // alg de fifo
        log_debug(logger, "...ejecucion FIFO"); 
        // TODO hacerlo correctamente
        t_list* procesosReady = dictionary_get(dic_planif_procesos, estado_a_string(READY));
        int size = list_size(procesosReady);
        if (size != NULL && size > 0){
            for (int i = 0; i < size; i++) {
                t_process* proc = (t_process*) list_get(procesosReady, i);
                desencolar(READY,proc);
                // TODO aplicar quantum
                unsleep(config_ks.rr_quantum * 1000); 

                encolar(EXEC, proc);  
                log_debug("  PID %d (prioridad %d) → READY\n", proc->pid, proc->prioridad);  
            }
        }
	}
	else if (string_equals_ignore_case(planAlg, "RR") ){
        // alg round robin
        log_debug(logger, "...ejecucion RR"); 
        // TODO hacerlo correctamente
        t_list* procesosReady = dictionary_get(dic_planif_procesos, estado_a_string(READY));
        int size = list_size(procesosReady);
        if (size != NULL && size > 0){
            for (int i = 0; i < size; i++) {
                t_process* proc = (t_process*) list_get(procesosReady, i);
                desencolar(READY,proc);
                // TODO aplicar quantum
                unsleep(config_ks.rr_quantum * 1000); 

                encolar(EXEC, proc);  
                log_debug("  PID %d (prioridad %d) → READY\n", proc->pid, proc->prioridad);  
            }
        }

	}
	else if (string_equals_ignore_case(planAlg, "CMN") ){ // Colas Multinivel
        /*
            Algoritmo de colas multinivel: se deﬁne una prioridad para cada proceso y cada prioridad tiene su
            propia cola. Puede haber muchas colas pero nosotros vamos a trabajar con 3: alta, media y baja. A su
            vez, cada cola puede usar su propio algoritmo. Es un algoritmo que sufre de starvation.
        */

       if (string_equals_ignore_case(config_ks.queue_preemption,"TRUE")){
            log_debug(logger, "queue_preemption -> TRUE"); 

            // al llegar un proceso de mayor prioridad, desaloja al que se está ejecutando (si es de menor prioridad)
            pasar_ready_a_exec_prioridad_alta();
       }
       else{
            log_debug(logger, "queue_preemption -> FALSE"); 
            // Una cola por nivel de prioridad. Cada cola usa FIFO o RR según QUEUES_ALGORITHMS.

       }

	}

    else {
        log_warning(logger, "ALG. (%s) NO ENCONTRADO!", planAlg); 
    }
}

// Controla que proceso pasar de NEW a READY/EXIT
// bajo un criterio
void planificarLargoPlazo(){

    log_debug(logger, "Moviendo procesos de NEW a READY...");  

    t_list* procesos_new = dictionary_get(dic_planif_procesos, estado_a_string(NEW));

}

// solo nuevo proceso con parametros dados
t_process* crear_proceso_nuevo(int pid, int prioridad, t_tipo_proc tipo) {  
    t_process* nuevo = (t_process*)malloc(sizeof(t_process));  
    nuevo->pid = pid;
    nuevo->ppid = NULL;  // no va tener padre
    nuevo->prioridad = prioridad;  
    nuevo->tipo = tipo;  
    nuevo->index = NULL; // cuando se agrega a la lista se asigna
    return nuevo;  
}

// crea uno nuevo en base al padre
t_process* crear_proceso_hijo(t_process* p_padre) {  
    t_process* nuevo = (t_process*)malloc(sizeof(t_process));  
    nuevo->pid = NULL;
    nuevo->ppid = p_padre->pid;
    nuevo->prioridad = NULL;  
    nuevo->tipo = p_padre->tipo;
    nuevo->index = NULL; // cuando se agrega a la lista se asigna
    return nuevo;  
}  
 

// Agrega proceso a su lista por estado  
void encolar(t_estado_proceso estado, t_process* proceso) {
    log_debug("Agregando nuevo proceso, pid: %d",proceso->pid);
    t_list* procesos = dictionary_get(dic_planif_procesos, estado_a_string(estado));
    proceso->index = list_add(procesos, proceso);
}  


// Desencolar el proceso de su lista
void desencolar(t_estado_proceso estado, t_process* proceso) {  
    log_debug("Quitando proceso, pid: %d",proceso->pid);
    t_list* procesos = dictionary_get(dic_planif_procesos, estado_a_string(estado));
    list_remove(procesos, proceso->index);
} 


// Mover procesos con prioridad mayor de READY a EXEC  
void pasar_ready_a_exec_prioridad_alta() {  

    t_estado_proceso tipoCola = READY;
    t_process* mayorPrio = obtener_mayor_prioridad(tipoCola);

    desencolar(tipoCola, mayorPrio);
    // TODO 
    unsleep(config_ks.rr_quantum * 1000); 

    encolar(EXEC, mayorPrio);  
}  

// TODO
t_process* buscar_proceso(t_estado_proceso cola, int pid){
    return NULL;
}