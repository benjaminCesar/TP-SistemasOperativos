#include <utils/hello.h>
#include "../include/globals.h"

void cargar_configuracion(char* path_config);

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
    sprintf(log_path, "./cpu_%s.log", argv[2]);
    sprintf(log_name, "CPU N°%s", argv[2]);
    logger = log_create(log_path, log_name, log_level_from_string(valores_cpu.log_level));
    
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        config_destroy(config);
        abort();
    }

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