#ifndef MEMORY_STICK_H_
#define MEMORY_STICK_H_

#include <commons/config.h>
#include <commons/log.h>
#include <stdlib.h>
#include <../../utils/include/init.h>
#include <../../utils/include/cliente.h>

typedef struct {
    char* log_level;
    int memory_delay;
} t_config_memory_stick;

extern t_config* config;
extern t_config_memory_stick* valores_memory_stick;
extern t_log* logger;

void cargar_configuracion(char* path);

#endif