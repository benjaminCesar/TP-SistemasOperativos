#include "conexion.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>

int crear_conexion(char* ip, char* puerto) {
    struct addrinfo hints;
    struct addrinfo* server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int resultado = getaddrinfo(ip, puerto, &hints, &server_info);
    if (resultado != 0) {
        fprintf(stderr, "Error en getaddrinfo: %s\n", gai_strerror(resultado));
        return -1;
    }

    int socket_cliente = socket(
        server_info->ai_family,
        server_info->ai_socktype,
        server_info->ai_protocol
    );

    if (socket_cliente == -1) {
        perror("Error creando socket");
        freeaddrinfo(server_info);
        return -1;
    }

    if (connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) == -1) {
        perror("Error conectando al servidor");
        close(socket_cliente);
        freeaddrinfo(server_info);
        return -1;
    }

    freeaddrinfo(server_info);
    return socket_cliente;
}

void liberar_conexion(int socket_cliente) {
    close(socket_cliente);
}