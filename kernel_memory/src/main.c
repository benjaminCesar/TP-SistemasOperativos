#include "../include/globals.h"
#include "../include/atencion_cpu.h"
#include "../include/atencion_swap.h"
#include "../include/atencion_ks.h"
#include "../include/atencion_ms.h"
#include <signal.h>

void cargar_configuracion(char* path_config);
void* atender_cliente(void* fd_conexion_ptr);
void finalizar_modulo();

/*
MODULO: KERNEL_MEMORY
	SERVIDOR DE: KERNEL_SCHEDULER, SWAP, CPUs, MEMORY_STICKs 
	CLIENTE DE: -
*/
int main(int argc, char* argv[]) {
    signal(SIGPIPE, SIG_IGN);
    if (argc != 2) {
        fprintf(stderr, "Uso: ./bin/kernel_memory [Archivo Config]\n");
        return EXIT_FAILURE;
    }

    cargar_configuracion(argv[1]);
    logger = log_create("./kernel_memory.log", "KERNEL_MEMORY", 1, log_level_from_string(config_km.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        config_destroy(config);
        abort();
    }

    lista_cpus    = inicializarListaYSemaforo();
    lista_procesos = inicializarListaYSemaforo();
    lista_sticks  = inicializarListaYSemaforo();
    pthread_mutex_init(&mutex_fd_swap, NULL);
    pthread_mutex_init(&mutex_swap_bloques, NULL);

    log_debug(logger, "Aguardando inicio de servidor");
    do {
        fd_escucha = iniciar_servidor(config_km.puerto_escucha, logger);
        if (fd_escucha < 0) usleep(250000);
    } while (fd_escucha < 0);
    while (1) {
        int fd_conexion = esperar_cliente(fd_escucha, logger);
        if (fd_conexion < 0) continue;

        int* fd_conexion_ptr = malloc(sizeof(int));
        if (fd_conexion_ptr == NULL) {
            log_error(logger, "Sin memoria para atender una nueva conexion");
            close(fd_conexion);
            continue;
        }
        *fd_conexion_ptr = fd_conexion;

        pthread_t thread;
        if (pthread_create(&thread, NULL, atender_cliente, fd_conexion_ptr) != 0) {
            log_error(logger, "No se pudo crear el hilo de atencion");
            close(fd_conexion);
            free(fd_conexion_ptr);
            continue;
        }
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

    config_km.log_level           = config_get_string_value(config, "LOG_LEVEL");
    config_km.segment_max_size    = config_get_int_value(config, "SEGMENT_MAX_SIZE");
    config_km.allocation_strategy = config_get_string_value(config, "ALLOCATION_STRATEGY");
    config_km.instrucion_delay    = config_get_int_value(config, "INSTRUCTION_DELAY");
    config_km.compaction_delay    = config_get_int_value(config, "COMPACTION_DELAY");
    config_km.scripts_basepath    = config_get_string_value(config, "SCRIPTS_BASEPATH");

    config_km.puerto_escucha      = config_get_string_value(config, "PUERTO_ESCUCHA");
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
        case KERNEL_SCHEDULER:
            atender_kernel_scheduler(fd_conexion);
            break;
        
        case SWAP:
            /*
            * Si el registro fue exitoso, la conexión queda almacenada
            * en fd_swap y no debe cerrarse al finalizar este hilo.
            */
            if (atender_swap(fd_conexion)) {
                return NULL;
            }

            break;
        
        case CPU:
            atender_cpu(fd_conexion);
            break;

        case MEMORY_STICK:
            /*
            * Si el registro fue exitoso, la conexión queda almacenada
            * y no debe cerrarse al finalizar este hilo.
            */
            if (atender_memory_stick(fd_conexion)) {
                return NULL;
            }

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
    
    log_destroy(logger);
    config_destroy(config);
    destruirListaYSemaforo(lista_cpus);
    destruirListaYSemaforo(lista_procesos);
    destruirListaYSemaforo(lista_sticks);
}