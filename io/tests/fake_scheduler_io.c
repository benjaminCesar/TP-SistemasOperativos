#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
//este modulo es para probar la conexion del io con el kernel sched
int main(int argc, char* argv[]) {

    if (argc < 2) {
        printf("Uso: ./fake_scheduler_io [PUERTO]\n");
        return EXIT_FAILURE;
    }

    char* puerto = argv[1];

    struct addrinfo hints;
    struct addrinfo* servinfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    getaddrinfo(NULL, puerto, &hints, &servinfo);

    int socket_servidor = socket(
        servinfo->ai_family,
        servinfo->ai_socktype,
        servinfo->ai_protocol
    );

    int opt = 1;
    setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    listen(socket_servidor, SOMAXCONN);

    freeaddrinfo(servinfo);

    printf("Fake Kernel Scheduler escuchando en puerto %s...\n", puerto);

    int socket_io = accept(socket_servidor, NULL, NULL);

    if (socket_io == -1) {
        perror("Error aceptando IO");
        close(socket_servidor);
        return EXIT_FAILURE;
    }

    printf("IO conectada!\n");

    int tamanio_tipo;
    recv(socket_io, &tamanio_tipo, sizeof(int), MSG_WAITALL);

    char* tipo_io = malloc(tamanio_tipo);
    recv(socket_io, tipo_io, tamanio_tipo, MSG_WAITALL);

    printf("Handshake recibido.\n");
    printf("Tipo de IO: %s\n", tipo_io);

    free(tipo_io);

    printf("Presiona ENTER para cerrar fake scheduler...\n");
    getchar();

    close(socket_io);
    close(socket_servidor);

    return EXIT_SUCCESS;
}