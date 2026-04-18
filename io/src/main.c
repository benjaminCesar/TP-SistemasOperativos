#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/log.h>

#include "io_config.h"
#include <utils/logging.h>
#include <utils/conexion.h>

int main(int argc, char* argv[]) {

    if (argc < 3) {
        printf("Uso: ./bin/io [ARCHIVO_CONFIG] [TIPO]\n");
        return EXIT_FAILURE;
    }

    char* path_config = argv[1];
    char* tipo_io = argv[2];

    if (strcmp(tipo_io, "STDIN") != 0 &&
        strcmp(tipo_io, "STDOUT") != 0 &&
        strcmp(tipo_io, "SLEEP") != 0) {
        printf("Tipo de IO invalido. Use STDIN, STDOUT o SLEEP\n");
        return EXIT_FAILURE;
    }

    t_config* ioConfig = io_config_create(path_config);
    t_io_config ioConfigValores = io_config_load(ioConfig);

    t_log_level log_level = log_level_from_string(ioConfigValores.log_level);
    t_log* ioLogger = create_logger("io.log", "io", true, log_level);

    log_info(ioLogger, "Modulo IO iniciado");
    log_info(ioLogger, "Tipo de IO: %s", tipo_io);
    log_info(ioLogger, "IP Kernel: %s", ioConfigValores.ip_kernel);
    log_info(ioLogger, "Puerto Kernel: %s", ioConfigValores.puerto_kernel);

    int conexion_kernel = crear_conexion(ioConfigValores.ip_kernel, ioConfigValores.puerto_kernel);

    if (conexion_kernel == -1) {
        log_error(ioLogger, "No se pudo conectar a Kernel Scheduler");
        config_destroy(ioConfig);
        log_destroy(ioLogger);
        return EXIT_FAILURE;
    }

    log_info(ioLogger, "## Conectado a Kernel Scheduler");

    liberar_conexion(conexion_kernel);
    config_destroy(ioConfig);
    log_destroy(ioLogger);

    return EXIT_SUCCESS;
}