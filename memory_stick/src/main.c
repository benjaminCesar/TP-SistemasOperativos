#include "../include/globals.h"
#include "../include/atencion_cpu.h"

void cargar_configuracion(char* path_config);
void* atender_cliente(void* fd_conexion_ptr);
void finalizar_modulo();

/*
MODULO: MEMORY_STICK
	SERVIDOR DE: CPUs
	CLIENTE DE: KERNEL_MEMORY
*/
int main(int argc, char* argv[]) {
    cargar_configuracion(argv[1]);
    // TODO Como generar un log y nombre de modulo distinto por cada Memory_Stick? Es esto necesario?
    logger = log_create("./memory_stick.log", "MEMORY_STICK", 1, log_level_from_string(config_ms.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        config_destroy(config);
        abort();
    }

    uint8_t respuesta = 0;
    km_cliente = crear_conexion(config_ms.ip_km, config_ms.puerto_km, logger);
    t_handshake* km_handshake = handshake_create(MEMORY_STICK);
    t_paquete* handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(km_handshake));
    paquete_send(handshake_paquete, km_cliente);
    paquete_destroy(handshake_paquete);
    handshake_destroy(km_handshake);
    recv(km_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);
    if(!respuesta) {
        liberar_conexion(km_cliente);
        finalizar_modulo();
        abort();
    }
    log_info(logger, "## Conectado a Kernel Memory");

    int fd_escucha = iniciar_servidor(config_ms.puerto_escucha, logger);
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

    finalizar_modulo();
    return 0;
}

void cargar_configuracion(char* path_config) {
    config = config_create(path_config);
    if (config == NULL) {
        fprintf(stderr, "Error: no se encontro el archivo de configuracion en: %s\n", path_config);
        abort();
    }

    config_ms.log_level      = config_get_string_value(config, "LOG_LEVEL");
    config_ms.memory_delay   = config_get_int_value(config, "MEMORY_DELAY");
    
    config_ms.puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    config_ms.ip_km          = config_get_string_value(config, "IP_KM");
    config_ms.puerto_km      = config_get_string_value(config, "PUERTO_KM");
}

void* atender_cliente(void* fd_conexion_ptr) {
    int fd_conexion = *(int*) fd_conexion_ptr;
    free(fd_conexion_ptr);

    t_paquete* paquete = paquete_recv(fd_conexion);
    if(paquete == NULL) return NULL;
    if(paquete->codigo_operacion != HANDSHAKE) {
        // TODO verificar si se debe enviar un mensaje a fd_conexion
        paquete_destroy(paquete);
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

        default:
            uint8_t respuesta = 0;
	        send(fd_conexion, &respuesta, sizeof(uint8_t), 0);
            return NULL;
            break;
        }
    }
    return NULL;
}

void finalizar_modulo() {
    config_destroy(config);

    log_destroy(logger);
}
