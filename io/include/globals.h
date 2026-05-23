#ifndef IO_GLOBALS_H_
#define IO_GLOBALS_H_

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

#include <commons/config.h>
#include <commons/log.h>

#include <conexiones/cliente.h>
#include <tads/paquete.h>
#include <tads/handshake.h>
#include <tads/io_payload.h>

typedef struct {
    char* log_level;
    char* ip_ks;
    char* puerto_ks;
} t_io_config;

typedef enum {
    STDIN = 0,
    STDOUT = 1,
    SLEEP = 2,
    IO_TIPO_INVALIDO = -1
} t_io_tipo;

extern t_io_config config_io;
extern t_log* logger;
extern t_config* config;
extern t_io_tipo tipo_io;
extern int ks_cliente;

char* io_tipo_to_string(t_io_tipo tipo_io);
t_io_tipo io_tipo_from_string(char* tipo_io);
bool io_tipo_es_valido(t_io_tipo tipo_io);

#endif