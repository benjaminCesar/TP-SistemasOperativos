#include "../include/globals.h"

void cargar_configuracion(char* path_config);
void conectarse_a_kernel_memory();
void finalizar_modulo();

/*
MODULO: SWAP
	SERVIDOR DE: -
	CLIENTE DE: KERNEL_MEMORY
*/
int main(int argc, char* argv[]) {
    cargar_configuracion(argv[1]);
    logger = log_create("./swap.log", "SWAP", 1, log_level_from_string(config_swap.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        config_destroy(config);
        abort();
    }
    
    conectarse_a_kernel_memory();
    log_info(logger, "## Conectado a Kernel Memory");

    sleep(20);
    finalizar_modulo();
    return 0;
}

void cargar_configuracion(char* path_config) {
    config = config_create(path_config);
    if (config == NULL) {
        fprintf(stderr, "Error: no se encontro el archivo de configuracion en: %s\n", path_config);
        abort();
    }

    config_swap.log_level      = config_get_string_value(config, "LOG_LEVEL");
    config_swap.swap_file_path = config_get_string_value(config, "SWAP_FILE_PATH");
    config_swap.swap_file_size = config_get_int_value(config, "SWAP_FILE_SIZE");
    config_swap.block_size     = config_get_int_value(config, "BLOCK_SIZE");

    config_swap.ip_km          = config_get_string_value(config, "IP_KM");
    config_swap.puerto_km      = config_get_string_value(config, "PUERTO_KM");
}

void conectarse_a_kernel_memory() {
    uint8_t respuesta = 0;

    log_debug(logger, "Aguardando que KERNEL_MEMORY inicie el servidor");
    do {
        km_cliente = crear_conexion(config_swap.ip_km, config_swap.puerto_km, logger);
    } while (km_cliente < 0);
    
    // t_handshake* km_handshake = handshake_create(SWAP);
    // t_paquete* handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(km_handshake));

    // Buffer con codigo_modulo + block_size + swap_file_size
    t_buffer* buffer = buffer_create(sizeof(t_codigo_modulo) + sizeof(int) + sizeof(int));
    t_codigo_modulo cod = SWAP;
    buffer_add(buffer, &cod, sizeof(t_codigo_modulo));
    buffer_add(buffer, &config_swap.block_size, sizeof(int));
    buffer_add(buffer, &config_swap.swap_file_size, sizeof(int));

    t_paquete* handshake_paquete = paquete_create(HANDSHAKE, buffer);
    int err = paquete_send(handshake_paquete, km_cliente);
    paquete_destroy(handshake_paquete);
    
    // int err = paquete_send(handshake_paquete, km_cliente);
    // paquete_destroy(handshake_paquete);
    // handshake_destroy(km_handshake);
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

void finalizar_modulo() {
    config_destroy(config);

    log_destroy(logger);
}