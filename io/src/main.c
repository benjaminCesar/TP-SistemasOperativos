#include <utils/hello.h>
#include "../include/globals.h"

void cargar_configuracion(char* path_config);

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