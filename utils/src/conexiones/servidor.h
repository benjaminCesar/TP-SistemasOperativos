#ifndef CONEXIONES_SERVIDOR_H_
#define CONEXIONES_SERVIDOR_H_

#include <stdlib.h>
#include <stdio.h>

int iniciar_servidor(char* puerto, t_log* logger);
int esperar_cliente(int socket_servidor);

#endif
