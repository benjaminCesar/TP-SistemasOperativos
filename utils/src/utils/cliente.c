#include "../include/cliente.h"

int crear_conexion(char *ip, char* puerto, t_log* logger, char* server_name)
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	int socket_cliente = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);

	// Fallo en crear socket
    if(socket_cliente == -1) {
        log_error(logger, "Error creando el socket para %s:%s", ip, puerto);
        return 0;
    }

	// conexion con server
	if(connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen)==-1){
		log_error(logger, "Error al conectar (a %s)", server_name);
        freeaddrinfo(server_info);
		return 0;
	}else{log_info(logger, "Cliente conectado en: %s", server_name);}
  

	freeaddrinfo(server_info);

	return socket_cliente;
}


int handshake(int socket_server, int valor, t_log* logger){
	int respuesta = 0;
    ssize_t bytes_recibidos = send(socket_server, &valor, sizeof(valor), 0); // Mando un valor que el server debe identificar (Por ahora es un 1 para todo cliente)

    if (bytes_recibidos == -1) {
        log_info(logger, "Error al enviar el handshake.");
        return 0;  // Error al enviar, terminamos la conexión
    }

    bytes_recibidos = recv(socket_server, &respuesta, sizeof(respuesta), MSG_WAITALL); // Recibo respuesta del server

    if (bytes_recibidos <= 0) {
        log_info(logger, "Error o desconexión inesperada al recibir el handshake.");
        return 0;  // Error o desconexión, terminamos la conexión
    }

	if(respuesta){
		log_info(logger,"Reconozco al servidor!");
		return 1;
	}else{
		log_info(logger,"Servidor desconocido. Terminando conexión...");
		liberar_conexion(socket_server);
		return 0; 
	}
}