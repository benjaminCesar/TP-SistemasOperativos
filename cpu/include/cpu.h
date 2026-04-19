#ifndef CPU_H_
#define CPU_H_

#include <commons/config.h>
#include <stdlib.h>
#include <../../utils/include/init.h>
#include <../../utils/include/cliente.h>

typedef struct {
    char* log_level;
} t_config_cpu;

extern t_config* config;
extern t_config_cpu valores_cpu;
extern t_log* logger;

void cargar_configuracion(char* path);

#endif