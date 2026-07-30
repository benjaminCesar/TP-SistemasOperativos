//#include "../include/globals.h"
#include "../include/atencion_cpu.h"
#include "../include/escuchar_km.h"
#include <signal.h>

void cargar_configuracion(char* path_config);
void* atender_cliente(void* fd_conexion_ptr);
void conectarse_a_kernel_memory(void);
void finalizar_modulo(void);

/*
MODULO: MEMORY_STICK
	SERVIDOR DE: CPUs
	CLIENTE DE: KERNEL_MEMORY
*/
int main(int argc, char* argv[]) {
    signal(SIGPIPE, SIG_IGN);
    if (argc != 3) {
        fprintf(stderr, "Uso: ./bin/memory_stick [Archivo Config] [Tamaño]\n");
        return EXIT_FAILURE;
    }

    cargar_configuracion(argv[1]);
    // TODO Como generar un log y nombre de modulo distinto por cada Memory_Stick? Es esto necesario?
    char log_path[96];
    char log_name[96];
    snprintf(log_path, sizeof(log_path), "./memory_stick_%s.log", config_ms.puerto_escucha);
    snprintf(log_name, sizeof(log_name), "MEMORY_STICK_%s", config_ms.puerto_escucha);
    logger = log_create(log_path, log_name, 1, log_level_from_string(config_ms.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        config_destroy(config);
        abort();
    }

    ms_tamanio = (uint32_t)atoi(argv[2]);
    log_debug(logger, "Tamaño de Memory Stick: %d", ms_tamanio);

    // reservamos la memoria del memory_stick
    memoria = calloc(ms_tamanio, 1);
    if (memoria == NULL) {
        log_error(logger, "No se pudo reservar memoria");
        finalizar_modulo();
        abort();
    }
    // inicializamos su mutex
    pthread_mutex_init(&mutex_memoria, NULL);

    conectarse_a_kernel_memory();
    log_info(logger, "## Conectado a Kernel Memory");
    // enviamos ms_tamanio a KERNEL_MEMORY
    t_registrar_stick* registrar_stick = registrar_stick_create(ms_tamanio, config_ms.ip_escucha, config_ms.puerto_escucha);
    t_buffer* buffer = registrar_stick_serializar(registrar_stick);
    t_paquete* p_registrar_stick = paquete_create(REGISTRAR_STICK, buffer);
    int err = paquete_send(p_registrar_stick, km_cliente);
    paquete_destroy(p_registrar_stick);
    registrar_stick_destroy(registrar_stick);
    if (err <= 0) {
        log_error(logger, "Hubo un cierre inseperado de la conexion con KERNEL_MEMORY");
        finalizar_modulo();
        abort();
    }

    // Hilo de escucha de KERNEL_MEMORY
    pthread_t hilo_escucha_km;
    pthread_create(&hilo_escucha_km, NULL, escuchar_km, NULL);
    pthread_detach(hilo_escucha_km);

    // Iniciar servidor para atender CPUs
    log_debug(logger, "Aguardando inicio de servidor");
    do {
        fd_escucha = iniciar_servidor(config_ms.puerto_escucha, logger);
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
    
    config_ms.ip_escucha     = config_get_string_value(config, "IP_ESCUCHA");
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
        if (km_cliente < 0) usleep(200000);
    } while (km_cliente < 0);
    
    t_handshake* km_handshake = handshake_create(MEMORY_STICK);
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
    if (memoria != NULL) free(memoria);

    if (km_cliente >= 0) liberar_conexion(km_cliente);
    if (fd_escucha >= 0) liberar_conexion(fd_escucha);
    pthread_mutex_destroy(&mutex_memoria);

    if (logger != NULL) log_destroy(logger);
    if (config != NULL) config_destroy(config);
}
