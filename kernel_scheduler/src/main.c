#include "../include/globals.h"
#include "../include/atencion_cpu.h"
#include "../include/atencion_io.h"

/*
MODULO: KERNEL_SCHEDULER
	SERVIDOR DE: CPUs, IOs
	CLIENTE DE: KERNEL_MEMORY
*/
int main(int argc, char* argv[]) {
    cargar_configuracion(argv[1]);
    logger = log_create("./kernel_scheduler.log", "KERNEL_SCHEDULER", 1, log_level_from_string(config_ks.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        string_array_destroy(config_ks.queues_algorithms);
        config_destroy(config);
        abort();
    }

    char* path_inicial = argv[2];
    
    conectarse_a_kernel_memory();
    log_info(logger, "## Conectado a Kernel Memory");
	
    log_debug(logger, "Aguardando inicio de servidor");
    do {
        fd_escucha = iniciar_servidor(config_ks.puerto_escucha, logger);
    } while (fd_escucha < 0);
    while (1) {
        pthread_t thread;
        int *fd_conexion_ptr = malloc(sizeof(int));
        *fd_conexion_ptr = esperar_cliente(fd_escucha, logger);
        pthread_create(&thread,
                        NULL,
                        (void*) atender_cliente,
                        fd_conexion_ptr);
        pthread_detach(thread);
    }

    close(fd_escucha);
    finalizar_modulo();
    return 0;
}

void cargar_configuracion(char* path_config) {
    config = config_create(path_config);
    if (config == NULL) {
        fprintf(stderr, "Error: no se encontro el archivo de configuracion en: %s\n", path_config);
        abort();
    }

    config_ks.log_level               = config_get_string_value(config, "LOG_LEVEL");
    config_ks.planification_algorithm = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    config_ks.queue_preemption        = config_get_string_value(config, "QUEUE_PREEMPTION");
    config_ks.rr_quantum              = config_get_int_value(config, "RR_QUANTUM");
    config_ks.suspension_timeout      = config_get_int_value(config, "SUSPENSION_TIMEOUT");

    config_ks.puerto_escucha          = config_get_string_value(config, "PUERTO_ESCUCHA");
    config_ks.ip_km                   = config_get_string_value(config, "IP_KM");
    config_ks.puerto_km               = config_get_string_value(config, "PUERTO_KM");

    // Devuelve char** terminado en NULL. Hay que liberarlo con string_array_destroy()
    // porque config_get_array_value() crea una copia nueva
    config_ks.queues_algorithms = config_get_array_value(config, "QUEUES_ALGORITHMS");
}

void conectarse_a_kernel_memory() {
    uint8_t respuesta = 0;

    log_debug(logger, "Aguardando que KERNEL_MEMORY inicie el servidor");
    do {
        km_cliente = crear_conexion(config_ks.ip_km, config_ks.puerto_km, logger);
    } while (km_cliente < 0);
    
    t_handshake* km_handshake = handshake_create(KERNEL_SCHEDULER);
    t_paquete* handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(km_handshake));
    
    int err = paquete_send(handshake_paquete, km_cliente);
    paquete_destroy(handshake_paquete);
    handshake_destroy(km_handshake);
    if (err <= 0) {
        log_debug(logger, "Error al enviar handshake a KERNEL_MEMORY");
        liberar_conexion(km_cliente);

        finalizar_modulo();
        abort();
    }

    err = recv(km_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);
    if (err <= 0) {
        log_debug(logger, "Error al recibir respuesta del handshake con KERNEL_MEMORY");
        liberar_conexion(km_cliente);

        finalizar_modulo();
        abort();
    }
    if (!respuesta) {
        log_debug(logger, "KERNEL_MEMORY rechazo el handshake. Respuesta: %d", respuesta);
        liberar_conexion(km_cliente);

        finalizar_modulo();
        abort();
    }

    // TODO tengo que ver donde inicializo el proceso 0 y la lista
    initColas(logger);
    crear_proc_inicial(logger);
}

void* atender_cliente(void* fd_conexion_ptr) {
    int fd_conexion = *(int*) fd_conexion_ptr;
    free(fd_conexion_ptr);

    
    t_paquete* paquete = paquete_recv(fd_conexion);
    if(paquete == NULL) { close(fd_conexion); return NULL; }
    if(paquete->codigo_operacion != HANDSHAKE) {
        // TODO verificar si se debe enviar un mensaje a fd_conexion
        log_debug(logger, "Codigo de operacion invalido: %d", paquete->codigo_operacion);
        paquete_destroy(paquete);
        close(fd_conexion);
        return NULL;
    } else {
        t_handshake* handshake = handshake_deserializar(paquete->buffer);
	    t_codigo_modulo codigo_modulo = handshake->codigo_modulo;
	    handshake_destroy(handshake);
        paquete_destroy(paquete);

        switch (codigo_modulo) 
        {
        case CPU:
            atender_cpu(fd_conexion);
            break;

        case IO:
            atender_io(fd_conexion);
            break;

        default:
            uint8_t respuesta = 0;
	        send(fd_conexion, &respuesta, sizeof(uint8_t), 0);
            close(fd_conexion);
            return NULL;
            break;
        }
    }
    close(fd_conexion);
    return NULL;
}

void finalizar_modulo() {
    string_array_destroy(config_ks.queues_algorithms);
    list_destroy(cola_procesos);
    
    log_destroy(logger);
    config_destroy(config);
}


void initColas(t_log *logger){
    log_debug(logger, "inicializando colas de procesos");
    init_cola(&cola_new);  
    init_cola(&cola_ready);  
    init_cola(&cola_exec); 
}

void crear_proc_inicial(t_log *logger){
	log_debug(logger, "crando proceso inicial");
	t_process *iniP = crear_proceso_nuevo(0, ALTA);
    encolar(&cola_new, iniP); 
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
        log_warn(logger, "ALG. (%s) NO ENCONTRADO!", planAlg); 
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

// Inicializar cola FIFO  
void init_cola(t_cola_proc* cola) {  
    cola->frente = NULL;  
    cola->final = NULL;  
    cola->cantidad = 0;  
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

// Desencolar el proceso más antiguo (FIFO)  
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