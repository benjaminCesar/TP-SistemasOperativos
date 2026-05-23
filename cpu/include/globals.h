#ifndef CPU_GLOBALS_H_
#define CPU_GLOBALS_H_

#include <stdint.h>
#include <sys/socket.h>
#include <pthread.h>

#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>

#include <utils/hello.h>
#include <conexiones/cliente.h>
#include <tads/paquete.h>
#include <tads/handshake.h>
#include <tads/pid.h>
#include <tads/peticion_contexto.h>
#include <tads/peticion_instruccion.h>
#include <tads/instruccion.h>

#include "./tads_locales/estado_cpu.h"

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
extern t_estado_cpu* cpu_estado;

extern t_log* logger;
extern t_config* config;
extern int cpu_id;
extern int ks_cliente;
extern int km_cliente;
extern int ms_cliente; // Variable temporal, ya que los ms_cliente seran dinamicos. Pueden conectarse en tiempo de ejecucion TODO

#endif