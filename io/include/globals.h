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

typedef enum {
    STDIN,
    STDOUT,
    SLEEP
} t_io_tipo;

extern t_io_config config_io;
extern t_log* logger;
extern t_config* config;
extern t_io_tipo tipo_io;
extern int ks_cliente;

char* io_tipo_to_string(t_io_tipo tipo_io);
t_io_tipo io_tipo_from_string(char* tipo_io);

#endif