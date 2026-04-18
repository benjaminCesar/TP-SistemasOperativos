#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>

#include "swap_config.h"
#include "swap_file.h"
#include <utils/logging.h>
#include <utils/conexion.h>

int main(int argc, char* argv[]) {

    if (argc < 2) {
        printf("Uso: ./bin/swap [ARCHIVO_CONFIG]\n");
        return EXIT_FAILURE;
    }

    char* path_config = argv[1];

    t_config* swapConfig = swap_config_create(path_config);
    t_swap_config swapConfigValores = swap_config_load(swapConfig);

    t_log_level log_level = log_level_from_string(swapConfigValores.log_level);
    t_log* swapLogger = create_logger("swap.log", "swap", true, log_level);

    FILE* archivoSwap = swap_file_open(swapConfigValores.swap_file_path, swapConfigValores.swap_file_size);

    if (archivoSwap == NULL) {
        log_error(swapLogger, "No se pudo abrir o crear el archivo SWAP");
        config_destroy(swapConfig);
        log_destroy(swapLogger);
        return EXIT_FAILURE;
    }

    log_info(swapLogger, "Modulo SWAP iniciado");
    log_info(swapLogger, "Path archivo SWAP: %s", swapConfigValores.swap_file_path);
    log_info(swapLogger, "Tamaño archivo SWAP: %d", swapConfigValores.swap_file_size);
    log_info(swapLogger, "Tamaño de bloque: %d", swapConfigValores.block_size);

    int conexion_memory = crear_conexion(swapConfigValores.ip_memory, swapConfigValores.puerto_memory);

    if (conexion_memory == -1) {
        log_error(swapLogger, "No se pudo conectar a Kernel Memory");
        fclose(archivoSwap);
        config_destroy(swapConfig);
        log_destroy(swapLogger);
        return EXIT_FAILURE;
    }

    log_info(swapLogger, "## Conectado a Kernel Memory");

    liberar_conexion(conexion_memory);
    fclose(archivoSwap);
    config_destroy(swapConfig);
    log_destroy(swapLogger);

    return EXIT_SUCCESS;
}