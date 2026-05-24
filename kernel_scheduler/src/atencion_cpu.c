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
                t_process *nuevoP = crear_proceso_nuevo(pidProx,BAJA);
                encolar(&cola_new, nuevoP); 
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
        planificarLargoPlazo(logger, &cola_new, &cola_ready);
	}
}


// Se encargará de gestionar las transiciones entre los estados READY y EXEC.
// Se selecciona primero el tipo de algoritmo.
void planificarCortoPlazo(t_log *logger, char** planAlg, t_cola_proc* cola_ready, t_cola_proc* cola_exec){
	
    if (string_equals_ignore_case(planAlg, "FIFO")){
        // alg de fifo

        log_debug(logger, "ejecutando procesos - ALG. FIFO"); 

        while (cola_ready->cantidad > 0) {  
            t_process* proceso = desencolar(cola_ready);  
            proceso->estadoP = EXEC;  
            encolar(cola_exec, proceso);  
            log_debug("  PID %d (prioridad %d) → READY\n",  proceso->pid, proceso->prioridad);  
        }
	}
	else if (string_equals_ignore_case(planAlg, "RR") ){
        // alg round
        while (cola_ready->cantidad > 0) {  
            t_process* proceso = desencolar(cola_ready);
            proceso->estadoP = EXEC;

            // TODO aplicar quantum
            unsleep(config_ks.rr_quantum * 1000); 

            encolar(cola_exec, proceso);  
            log_debug("  PID %d (prioridad %d) → READY\n",  proceso->pid, proceso->prioridad);  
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
            pasar_ready_a_exec_prioridad_alta(logger, cola_ready, cola_exec);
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

// Se encargará de ingresar Procesos de NEW a READY
void planificarLargoPlazo(t_log *logger, t_cola_proc* cola_new, t_cola_proc* cola_ready){

    log_debug(logger, "Moviendo procesos de NEW a READY...");  

    while (cola_new->cantidad > 0) {  
        t_process* proceso = desencolar(cola_new);  
        proceso->estadoP = READY;  
        encolar(cola_ready, proceso);  
        log_debug("  PID %d (prioridad %d) → READY\n",  proceso->pid, proceso->prioridad);  
    }  
}


t_process* crear_proceso_nuevo(int pid, t_proc_prioridad prioridad) {  
    t_process* nuevo = (t_process*)malloc(sizeof(t_process));  
    nuevo->pid = pid;  
    nuevo->prioridad = prioridad;  
    nuevo->estadoP = NEW;  
    return nuevo;  
}  
 

// Encolar un proceso (llegada a la cola READY)  
void encolar(t_cola_proc* cola, t_process* proceso) {  
    Nodo* nuevo_nodo = (Nodo*)malloc(sizeof(Nodo));  
    nuevo_nodo->proceso = proceso;  
    nuevo_nodo->siguiente = NULL;  

    if (cola->final == NULL) {  
        cola->frente = nuevo_nodo;  
        cola->final = nuevo_nodo;  
    } else {  
        cola->final->siguiente = nuevo_nodo;  
        cola->final = nuevo_nodo;  
    }  
    cola->cantidad++;  
}  

// Desencolar el proceso más antiguo  
t_process* desencolar(t_cola_proc* cola) {  
    if (cola->frente == NULL)  
        return NULL;  

    Nodo* nodo_eliminar = cola->frente;  
    t_process* proceso = nodo_eliminar->proceso;  

    cola->frente = cola->frente->siguiente;  
    if (cola->frente == NULL)  
        cola->final = NULL;  

    free(nodo_eliminar);  
    cola->cantidad--;  

    return proceso;  
} 

// Obtener el primer proceso sin desencolarlo  
t_process* peek(t_cola_proc* cola) {  
    if (cola->frente == NULL)  
        return NULL;  
    return cola->frente->proceso;  
}  


// Mover procesos con prioridad ALTA de READY a EXEC  
void pasar_ready_a_exec_prioridad_alta(t_log *logger, t_cola_proc* cola_ready, t_cola_proc* cola_exec) {  

    // Cola temporal para procesos que NO son ALTA  
    t_cola_proc cola_temporal;  
    init_cola(&cola_temporal);  

    int contador_altas = 0;  

    while (cola_ready->cantidad > 0) {  
        t_process* proceso = desencolar(cola_ready);  

        if (proceso->prioridad == ALTA) {  
            proceso->estadoP = EXEC;  
            encolar(cola_exec, proceso);  
            contador_altas++;  
            log_debug(logger,"...PID %d (ALTA) → EXEC\n", proceso->pid);  
        } else {  
            // Se guarda temporalmente para devolverlo a READY después  
            encolar(&cola_temporal, proceso);  
        }  
    }  

    // Devolver los procesos no-ALTA a la cola READY (en el mismo orden FIFO)  
    while (cola_temporal.cantidad > 0) {  
        t_process* proceso = desencolar(&cola_temporal);  
        encolar(cola_ready, proceso);  
    }  

    log_debug(logger, "Total procesos ALTA movidos a EXEC: %d", contador_altas);  
    log_debug(logger, "Procesos restantes en READY: %d", cola_ready->cantidad);  
}  