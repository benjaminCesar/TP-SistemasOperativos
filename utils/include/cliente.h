#ifndef CLIENTE_H_
#define CLIENTE_H_

#include "init.h"
#include<stdio.h>
#include<stdlib.h>
#include<signal.h>
#include<sys/socket.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>

int crear_conexion(char *ip, char* puerto, t_log* logger, char* server_name);

int handshake(int socket_server, int valor_handshake, t_log* logger);

#endif 