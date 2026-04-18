#ifndef IO_CONFIG_H_
#define IO_CONFIG_H_

#include <commons/config.h>

typedef struct {
    char* log_level;
    char* ip_kernel;
    char* puerto_kernel;
} t_io_config;

t_config* io_config_create(char* path);
t_io_config io_config_load(t_config* config);

#endif