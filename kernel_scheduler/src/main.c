#include "../include/globals.h"
#include "../include/atencion_cpu.h"
#include "../include/atencion_io.h"
#include "../include/main.h"

void* atender_cliente(void* fd_conexion_ptr);

/*
    TODO:

    - mediano plazo
    - corto plzo
    - largo plazo
    - syscall
    - mutex 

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

    // Path al Proceso Inicial, el cual será el PID 0 del sistema, 
    // que siempre tendrá prioridad máxima, y a partir del cual se crearán los demás Procesos.
    char* path_inicial = argv[2];
    log_info(logger, "## Proceso inicial path: %s",path_inicial);

    conectarse_a_kernel_memory();
    log_info(logger, "## Conectado a Kernel Memory");
	
    log_debug(logger, "Iniciando servidor...");
    
    intiAlgoritmosPlanificacion(logger);
    crear_proc_inicial(logger);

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

        switch (codigo_modulo) {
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
    log_destroy(logger);
    config_destroy(config);
}


void intiAlgoritmosPlanificacion(t_log* logger){
    log_debug(logger, "...inicializando algoritmo de planificacion elegido...");
    init_planificacion();
}

// proceso 0
void crear_proc_inicial(){
    t_estado_proceso estado = NEW;
    int pid = 0;
    log_info(logger, "## (%d) Se crea el proceso - Estado: %s",pid,estado_a_string(estado));
	t_process *iniP = crear_proceso_nuevo(pid, INT_MAX, CPU);
    encolar(estado, iniP); 
}
