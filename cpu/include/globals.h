#ifndef CPU_GLOBALS_H_
#define CPU_GLOBALS_H_

#ifndef MIN
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#endif

#include <stdint.h>
#include <sys/socket.h>
#include <pthread.h>
#include <math.h>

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
#include <tads/memory_stick_alta.h>
#include <tads/ms_read_write.h>

#include "./tads_locales/estado_cpu.h"
#include "./tads_locales/memory_stick_entry.h"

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

extern pthread_mutex_t mutex_memory_sticks; // mutex para proteger el acceso a la lista de memory sticks;
extern t_list* memory_sticks; // lista de t_memory_stick_entry

extern t_log* logger;
extern t_config* config;
extern int cpu_id;
extern int ks_cliente;
extern int km_cliente;
extern int ms_cliente; // Variable temporal, ya que los ms_cliente seran dinamicos. Pueden conectarse en tiempo de ejecucion TODO
extern int tam_max_segmento;

#endif