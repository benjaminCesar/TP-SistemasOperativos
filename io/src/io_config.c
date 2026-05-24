#include "io_config.h"
#include <stdio.h>
#include <stdlib.h>

t_config* io_config_create(char* path) {
    t_config* config = config_create(path);

    if (config == NULL) {
        printf("No se pudo leer el archivo de configuracion: %s\n", path);
        exit(EXIT_FAILURE);
    }

    return config;
}

t_io_config io_config_load(t_config* config) {
    t_io_config io_config;

    io_config.log_level = config_get_string_value(config, "LOG_LEVEL");
    io_config.ip_kernel = config_get_string_value(config, "IP_KERNEL");
    io_config.puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");

    return io_config;
}