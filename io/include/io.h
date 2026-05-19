#ifndef IO_H_
#define IO_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/socket.h>

#include <commons/log.h>

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
#include "io_config.h"

typedef enum {
    IO_OP_SLEEP = 1,
    IO_OP_STDIN = 2,
    IO_OP_STDOUT = 3,
    IO_FIN = 4
} t_io_op;

extern t_log* logger;
extern int fd_kernel_scheduler;
extern char* tipo_io;

bool tipo_io_valido(char* tipo);

void conectar_a_kernel_scheduler();
void enviar_handshake_io();
void esperar_peticiones_kernel();

void atender_sleep();
void atender_stdin();
void atender_stdout();

void enviar_fin_io(int pid);

#endif