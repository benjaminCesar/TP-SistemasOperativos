#ifndef SWAP_CONFIG_H_
#define SWAP_CONFIG_H_

#include <commons/config.h>

typedef struct {
    char* log_level;
    char* ip_memory;
    char* puerto_memory;
    char* swap_file_path;
    int swap_file_size;
    int block_size;
} t_swap_config;

t_config* swap_config_create(char* path);
t_swap_config swap_config_load(t_config* config);

#endif