#ifndef KM_GLOBALS_H_
#define KM_GLOBALS_H_

#include <stdint.h>
#include <sys/socket.h>
#include <pthread.h>

#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>

#include <utils/hello.h>
#include <conexiones/servidor.h>
#include <tads/paquete.h>
#include <tads/handshake.h>

extern int variable_global;

typedef struct {
    char* log_level;
    int   segment_max_size;
    char* allocation_strategy;
    int   instrucion_delay;
    int   compaction_delay;
    char* scripts_basepath;

    char* puerto_escucha;
} t_km_config;

extern t_km_config config_km;
extern t_log* logger;
extern t_config* config;
extern int fd_escucha;

#endif