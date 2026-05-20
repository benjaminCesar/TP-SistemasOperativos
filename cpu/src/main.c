#include "../include/globals.h"

void cargar_configuracion(char* path_config);
void finalizar_modulo();

/*
MODULO: CPU
	SERVIDOR DE: -
	CLIENTE DE: KERNEL_SCHEDULER, KERNEL_MEMORY, MEMORY_STICKs
*/
int main(int argc, char* argv[]) {
    int identificador = atoi(argv[2]);
    //cargar_configuracion(argv[1]);
    cargar_configuracion("./cpu.config");

    char log_path[20];
    char log_name[20];
    sprintf(log_path, "./cpu_%d.log", identificador);
    sprintf(log_name, "CPU N°%d", identificador);
    logger = log_create(log_path, log_name, 1, log_level_from_string(config_cpu.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        config_destroy(config);
        abort();
    }

    //conectar a kernel_scheduler
    uint8_t ks_respuesta = 0;
    ks_cliente = crear_conexion(config_cpu.ip_ks, config_cpu.puerto_ks, logger);
    t_handshake* ks_handshake = handshake_create(CPU);
    t_paquete* ks_handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(ks_handshake));
    paquete_send(ks_handshake_paquete, ks_cliente);
    recv(ks_cliente, &ks_respuesta, sizeof(uint8_t), MSG_WAITALL);
    handshake_destroy(ks_handshake);
    paquete_destroy(ks_handshake_paquete);
    if(!ks_respuesta) {
        liberar_conexion(ks_cliente);
        finalizar_modulo();
        abort();
    }

    //conectar a kernel_memory
    uint8_t km_respuesta = 0;
    km_cliente = crear_conexion(config_cpu.ip_km, config_cpu.puerto_km, logger);
    t_handshake* km_handshake = handshake_create(CPU);
    t_paquete* km_handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(km_handshake));
    paquete_send(km_handshake_paquete, km_cliente);
    recv(km_cliente, &km_respuesta, sizeof(uint8_t), MSG_WAITALL);
    handshake_destroy(km_handshake);
    paquete_destroy(km_handshake_paquete);
    if(!km_respuesta) {
        liberar_conexion(ks_cliente);
        liberar_conexion(km_cliente);
        finalizar_modulo();
        abort();
    }

   //Como reconocer los distintos memory sticks que se pueden ir conectando en medio de la ejecucion?? Y conectarse a ellos??
    uint8_t ms_respuesta = 0;
    ms_cliente = crear_conexion(config_cpu.ip_ms, config_cpu.puerto_ms, logger);
    t_handshake* ms_handshake = handshake_create(CPU);
    t_paquete* ms_handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(ms_handshake));
    paquete_send(ms_handshake_paquete, ms_cliente);
    recv(ms_cliente, &ms_respuesta, sizeof(uint8_t), MSG_WAITALL);
    handshake_destroy(ms_handshake);
    paquete_destroy(ms_handshake_paquete);
    if(!ms_respuesta) {
        liberar_conexion(ks_cliente);
        liberar_conexion(km_cliente);
        liberar_conexion(ms_cliente);
        finalizar_modulo();
        abort();
    }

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

    config_cpu.log_level = config_get_string_value(config, "LOG_LEVEL");

    config_cpu.ip_km     = config_get_string_value(config, "IP_KM");
    config_cpu.puerto_km = config_get_string_value(config, "PUERTO_KM");
    config_cpu.ip_ks     = config_get_string_value(config, "IP_KS");
    config_cpu.puerto_ks = config_get_string_value(config, "PUERTO_KS");
    // TODO Si existe mas de un memory_stick, cada uno debe tener su propio puerto y su propia ip?
    // El cpu como reconoce esos puertos y esas ip?
    config_cpu.ip_ms     = config_get_string_value(config, "IP_MS");
    config_cpu.puerto_ms = config_get_string_value(config, "PUERTO_MS");
}

void finalizar_modulo() {
    config_destroy(config);

    log_destroy(logger);
}