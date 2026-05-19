#ifndef KS_GLOBALS_H_
#define KS_GLOBALS_H_

#include <commons/config.h>
#include <commons/log.h>

extern int variable_global;
typedef struct {
    char* log_level;
    char*  planification_algorithm;
    char** queues_aglorithms;
    int    rr_quantum;
    char*  queue_preemption;
    int    suspension_timeout;

    char*  puerto_escucha;
    char*  ip_km;
    char*  puerto_km;
} t_ks_config;

extern t_ks_config config_ks;
extern t_log* logger;
extern t_config* config;

#endif