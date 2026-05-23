#include "../include/globals.h"
#include "../include/atencion_cpu.h"

void cargar_configuracion(char* path_config);
void* atender_cliente(void* fd_conexion_ptr);
void conectarse_a_kernel_memory();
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

    ms_tamanio = atoi(argv[2]);
    log_debug(logger, "Tamaño de Memory Stick: %d", ms_tamanio);

    conectarse_a_kernel_memory();
    log_info(logger, "## Conectado a Kernel Memory");

    log_debug(logger, "Aguardando inicio de servidor");
    do {
        fd_escucha = iniciar_servidor(config_ms.puerto_escucha, logger);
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

void conectarse_a_kernel_memory() {
    uint8_t respuesta = 0;

    log_debug(logger, "Aguardando que KERNEL_MEMORY inicie el servidor");
    do {
        km_cliente = crear_conexion(config_ms.ip_km, config_ms.puerto_km, logger);
    } while (km_cliente < 0);

    // Armar buffer con codigo_modulo + tamanio
    t_buffer* buffer = buffer_create(sizeof(t_codigo_modulo) + sizeof(uint32_t));
    t_codigo_modulo cod = MEMORY_STICK;
    buffer_add(buffer, &cod, sizeof(t_codigo_modulo));
    buffer_add_uint32(buffer, (uint32_t)ms_tamanio);

    // t_buffer* buffer = buffer_create(sizeof(uint32_t));
    // buffer_add_uint32(buffer, ms_tamanio);
    // t_handshake* km_handshake = handshake_create(MEMORY_STICK);
    t_paquete* handshake_paquete = paquete_create(HANDSHAKE, buffer);
    
    int err = paquete_send(handshake_paquete, km_cliente);
    paquete_destroy(handshake_paquete);
    // handshake_destroy(km_handshake);
    if (err <= 0) {
        log_debug(logger, "Error al enviar handshake a KERNEL_MEMORY");
        liberar_conexion(km_cliente);

        finalizar_modulo();
        abort();
    }

    err = recv(km_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);
    if (err <= 0) {
        log_debug(logger, "Error al recibir respuesta del handshake con KERNEL_MEMORY. Respuesta: %d", respuesta);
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

void finalizar_modulo() {
    config_destroy(config);

    log_destroy(logger);
}
