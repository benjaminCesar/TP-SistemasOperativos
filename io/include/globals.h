#ifndef IO_GLOBALS_H_
#define IO_GLOBALS_H_

#include "commons/log.h"
#include "commons/config.h";

extern int variable_global;

typedef struct {
    char* log_level;

    char* ip_ks;
    char* puerto_ks;
} t_io_config;

extern t_io_config config_io;
extern t_log* logger;
extern t_config* config;

#endif