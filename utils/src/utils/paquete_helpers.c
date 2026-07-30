#include <utils/paquete_helpers.h>
#include <errno.h>

// Retorna bytes enviados, -1 en error, 0 si se cerró la conexión.
int send_all(int socket_fd, void* buffer, uint32_t size) {
    uint32_t enviados = 0;
    char* bytes = buffer;

    while (enviados < size) {
        ssize_t resultado = send(socket_fd, bytes + enviados, size - enviados, MSG_NOSIGNAL);
        if (resultado < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (resultado == 0) return 0;
        enviados += (uint32_t) resultado;
    }
    return (int) enviados;
}

// Retorna bytes recibidos, -1 en error, 0 si se cerró la conexión.
int recv_all(int socket_fd, void* buffer, uint32_t size) {
    uint32_t recibidos = 0;
    char* bytes = buffer;

    while (recibidos < size) {
        ssize_t resultado = recv(socket_fd, bytes + recibidos, size - recibidos, 0);
        if (resultado < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (resultado == 0) return 0;
        recibidos += (uint32_t) resultado;
    }
    return (int) recibidos;
}
