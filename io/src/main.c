#include "../include/globals.h"

void cargar_configuracion(char* path_config);
void conectarse_a_kernel_scheduler();
void finalizar_modulo();

/*
MODULO: IO
	SERVIDOR DE: -
	CLIENTE DE: KERNEL_SCHEDULER
*/
int main(int argc, char* argv[]) {
    cargar_configuracion(argv[1]);
    // TODO Crear logs distintos segun el tipo de IO
    logger = log_create("./io.log", "IO", 1, log_level_from_string(config_io.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        config_destroy(config);
        abort();
    }

    tipo_io = io_tipo_from_string(argv[2]);
    log_debug(logger, "tipo io: %s", io_tipo_to_string(tipo_io));

    conectarse_a_kernel_scheduler();
    log_info(logger, "## Conectado a Kernel Scheduler");
    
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

    config_io.log_level = config_get_string_value(config, "LOG_LEVEL");

    config_io.ip_ks     = config_get_string_value(config, "IP_KS");
    config_io.puerto_ks = config_get_string_value(config, "PUERTO_KS");
}

void conectarse_a_kernel_scheduler() {
    uint8_t respuesta = 0;

    log_debug(logger, "Aguardando que KERNEL_SCHEDULER inicie el servidor");
    do {
        ks_cliente = crear_conexion(config_io.ip_ks, config_io.puerto_ks, logger);
    } while (ks_cliente < 0);

    t_handshake* ks_handshake = handshake_create(IO);
    t_paquete* ks_handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(ks_handshake));
    
    int err = paquete_send(ks_handshake_paquete, ks_cliente);
    handshake_destroy(ks_handshake);
    paquete_destroy(ks_handshake_paquete);
    if (err <= 0) {
        log_debug(logger, "Error al enviar handshake a KERNEL_SCHEDULER");
        liberar_conexion(ks_cliente);

        finalizar_modulo();
        abort();
    }

    err = recv(ks_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);
    if (err <= 0) {
        log_debug(logger, "Error al recibir respuesta del handshake con KERNEL_SCHEDULER");
        liberar_conexion(ks_cliente);

        finalizar_modulo();
        abort();
    }
    if(!respuesta) {
        log_debug(logger, "KERNEL_SCHEDULER rechazo el handshake. Respuesta: %d", respuesta);
        liberar_conexion(ks_cliente);

        finalizar_modulo();
        abort();
    }
}

void finalizar_modulo() {
    config_destroy(config);

    log_destroy(logger);
}