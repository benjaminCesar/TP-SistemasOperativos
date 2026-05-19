#ifndef MS_GLOBALS_H_
#define MS_GLOBALS_H_

#include <commons/config.h>
#include <commons/log.h>

extern int variable_global;

typedef struct {
    char* log_level;
    int memory_delay;

    char* puerto_escucha;
    char* ip_km;
    char* puerto_km;
} t_ms_config;

extern t_ms_config config_ms;
extern t_log* logger;
extern t_config* config;

#endif