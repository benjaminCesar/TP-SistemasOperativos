#ifndef CONEXIONES_CLIENTE_H_
#define CONEXIONES_CLIENTE_H_

#include <stdlib.h>
#include <stdio.h>
#include "commons/log.h"

int crear_conexion(char *ip, char* puerto, t_log* logger);
void liberar_conexion(int socket_cliente);

#endif
