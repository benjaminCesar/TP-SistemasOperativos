#include "../include/swap_config.h"
#include <stdio.h>
#include <stdlib.h>

t_config* swap_config_create(char* path) {
    t_config* config = config_create(path);

    if (config == NULL) {
        printf("No se pudo leer el archivo de configuracion: %s\n", path);
        exit(EXIT_FAILURE);
    }

    return config;
}

t_swap_config swap_config_load(t_config* config) {
    t_swap_config swap_config;

    swap_config.log_level = config_get_string_value(config, "LOG_LEVEL");
    swap_config.ip_memory = config_get_string_value(config, "IP_MEMORY");
    swap_config.puerto_memory = config_get_string_value(config, "PUERTO_MEMORY");
    swap_config.swap_file_path = config_get_string_value(config, "SWAP_FILE_PATH");
    swap_config.swap_file_size = config_get_int_value(config, "SWAP_FILE_SIZE");
    swap_config.block_size = config_get_int_value(config, "BLOCK_SIZE");

    return swap_config;
}