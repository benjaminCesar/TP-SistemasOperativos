#ifndef SWAP_GLOBALS_H_
#define SWAP_GLOBALS_H_

#include "commons/log.h"
#include "commons/config.h"

extern int variable_global;

typedef struct {
    char* log_level;
    char* swap_file_path;
    int   swap_file_size;
    int   block_size;

    char* ip_km;
    char* puerto_km;
} t_swap_config;

extern t_swap_config config_swap;
extern t_log* logger;
extern t_config* config;


#endif