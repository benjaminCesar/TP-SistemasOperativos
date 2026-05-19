#include "../include/io_config.h"

t_config* io_config = NULL;
t_config_io valores_io;

void cargar_configuracion(char* path) {
    io_config = config_create(path);

    if (io_config == NULL) {
        perror("Archivo de configuracion de IO no encontrado\n");
        abort();
    }

    valores_io.log_level = config_get_string_value(io_config, "LOG_LEVEL");
    valores_io.ip_kernel = config_get_string_value(io_config, "IP_KERNEL");
    valores_io.puerto_kernel = config_get_string_value(io_config, "PUERTO_KERNEL");
}

void destruir_configuracion() {
    if (io_config != NULL) {
        config_destroy(io_config);
    }
}