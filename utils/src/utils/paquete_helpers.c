#include <utils/paquete_helpers.h>

// Retorna bytes enviados, -1 en error, 0 si se cerró la conexión
int send_all(int socket, void* buffer, uint32_t size) {
    uint32_t enviados = 0;
    while (enviados < size) {
        int resultado = send(socket, buffer + enviados, size - enviados, 0);
        if (resultado == -1) return -1;
        if (resultado == 0) return 0;
        enviados += resultado;
    }
    return enviados;
}

// Retorna bytes recibidos, -1 en error, 0 si se cerró la conexión
int recv_all(int socket, void* buffer, uint32_t size) {
    uint32_t recibidos = 0;
    while (recibidos < size) {
        int resultado = recv(socket, buffer + recibidos, size - recibidos, 0);
        if (resultado == -1) return -1;
        if (resultado == 0) return 0;
        recibidos += resultado;
    }
    return recibidos;
}