#include "../include/servidor.h"
#include <bits/pthreadtypes.h>

// Recibe el puerto, logger y nombre del servidor que lo utiliza
int iniciar_servidor(char* puerto, t_log* logger, char* tipo_server){
	int socket_servidor;

	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, puerto, &hints, &servinfo);

	// Creamos el socket de escucha del servidor
	socket_servidor = socket(servinfo->ai_family,
                        servinfo->ai_socktype,
                        servinfo->ai_protocol);

	// Asociamos el socket a un puerto
	bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
	listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_info(logger,"\tServidor: %s\n", tipo_server);
    log_info(logger, "Listo para recibir al modulo cliente\n");

	return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log* logger){
	// Aceptamos un nuevo cliente
	int socket_cliente;
	socket_cliente = accept(socket_servidor, NULL, NULL);

    if (socket_cliente == -1) { // Verificamos si hubo un error
        log_error(logger, "Error al aceptar la conexión: %s", strerror(errno));
        return -1; // Retornamos -1 en caso de error
    }else{
		log_info(logger,"Se conecto un cliente!");
	}

	return socket_cliente;
}

int recibir_operacion(int socket_cliente){
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}

void iniciar_servidor_multihilo(int fd_escucha, void* (*atender_cliente)(void*)) {
    while (1) {
        pthread_t thread;
        int *fd_conexion_ptr = malloc(sizeof(int));
        *fd_conexion_ptr = accept(fd_escucha, NULL, NULL);
        pthread_create(&thread,
                        NULL,
                        atender_cliente,
                        fd_conexion_ptr);
        pthread_detach(thread);
    }
}