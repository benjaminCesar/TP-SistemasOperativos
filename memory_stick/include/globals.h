#ifndef MS_GLOBALS_H_
#define MS_GLOBALS_H_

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
#include <tads/operaciones_km_ms.h>
#include <tads/ms_read_write.h>

extern int variable_global;

typedef struct {
    char* log_level;
    int memory_delay;

    char* ip_escucha;
    char* puerto_escucha;
    char* ip_km;
    char* puerto_km;
} t_ms_config;

extern t_ms_config config_ms;
extern t_log* logger;
extern t_config* config;

extern int km_cliente;
extern int fd_escucha;

extern uint32_t ms_tamanio;
extern pthread_mutex_t mutex_memoria;
extern char* memoria;

#endif