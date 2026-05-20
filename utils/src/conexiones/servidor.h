#ifndef CONEXIONES_SERVIDOR_H_
#define CONEXIONES_SERVIDOR_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include "commons/log.h"

/* Devuelve -1 en caso de error. Desde el caller se debe decidir
como manejar el error */
int iniciar_servidor(char* puerto, t_log* logger);

/* Devuelve -1 en caso de error GRAVE. Desde el caller se debe decidir
como manejar el error */
int esperar_cliente(int socket_servidor, t_log* logger);

#endif
