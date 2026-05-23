#ifndef CONEXIONES_CLIENTE_H_
#define CONEXIONES_CLIENTE_H_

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
int crear_conexion(char *ip, char* puerto, t_log* logger);
void liberar_conexion(int socket_cliente);

#endif
