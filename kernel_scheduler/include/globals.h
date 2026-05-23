#ifndef KS_GLOBALS_H_
#define KS_GLOBALS_H_

#include <stdint.h>
#include <sys/socket.h>
#include <pthread.h>

#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>

#include <utils/hello.h>
#include <conexiones/cliente.h>
#include <conexiones/servidor.h>
#include <tads/paquete.h>
#include <tads/handshake.h>

extern int variable_global;
typedef struct {
    char* log_level;
    char*  planification_algorithm;
    char** queues_algorithms;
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
extern int km_cliente;
extern int fd_escucha;

#endif