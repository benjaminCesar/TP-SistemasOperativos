#include <utils/hello.h>
#include "../include/globals.h"

void cargar_configuracion(char* path_config);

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


