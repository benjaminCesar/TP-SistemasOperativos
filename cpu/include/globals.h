#ifndef CPU_GLOBALS_H_
#define CPU_GLOBALS_H_

#include <commons/config.h>
#include <commons/log.h>

extern int variable_global;

typedef struct {
    char* log_level;

    char* ip_km;
    char* puerto_km;
    char* ip_ks;
    char* puerto_ks;
    char* ip_ms;
    char* puerto_ms;
} t_cpu_config;

extern t_cpu_config config_cpu;
extern t_log* logger;
extern t_config* config;

#endif