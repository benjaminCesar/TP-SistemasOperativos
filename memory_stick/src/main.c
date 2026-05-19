#include <utils/hello.h>
#include "../include/globals.h"

void cargar_configuracion(char* path_config);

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