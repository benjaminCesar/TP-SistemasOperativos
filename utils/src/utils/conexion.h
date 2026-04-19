#ifndef CONEXION_H_
#define CONEXION_H_

int crear_conexion(char* ip, char* puerto);
void liberar_conexion(int socket_cliente);

#endif