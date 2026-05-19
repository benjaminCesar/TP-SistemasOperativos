#ifndef IO_CONFIG_H_
#define IO_CONFIG_H_

#include <stdio.h>
#include <stdlib.h>
#include <commons/config.h>

typedef struct {
    char* log_level;
    char* ip_kernel;
    char* puerto_kernel;
} t_config_io;

extern t_config* io_config;
extern t_config_io valores_io;

void cargar_configuracion(char* path);
void destruir_configuracion();

#endif