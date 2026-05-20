#ifndef IO_GLOBALS_H_
#define IO_GLOBALS_H_

#include <stdint.h>
#include <sys/socket.h>

#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>

#include <utils/hello.h>
#include <conexiones/cliente.h>
#include <tads/paquete.h>
#include <tads/handshake.h>

extern int variable_global;

typedef struct {
    char* log_level;

    char* ip_ks;
    char* puerto_ks;
} t_io_config;

extern t_io_config config_io;
extern t_log* logger;
extern t_config* config;
extern int ks_cliente;

#endif