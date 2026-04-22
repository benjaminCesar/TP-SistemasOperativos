#include "../include/comunicaciones.h"

void* atender_nuevo_cliente(void* fd_cliente_ptr) {
    int fd_cliente = *(int*) fd_cliente_ptr;
    free(fd_cliente_ptr); // Liberamos el puntero que creamos en el main

    // Se recibe el codigod de operacion
    op_code cop = recibir_operacion(fd_cliente);

    switch (cop) {
        case HANDSHAKE_SCHEDULER:
            // LOG MÍNIMO OBLIGATORIO
            log_info(memoria_logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_cliente);
            // atender_peticiones_scheduler(fd_cliente);
            break;

        case HANDSHAKE_CPU:
            log_info(memoria_logger, "## CPU Conectada - FD del socket: %d", fd_cliente);
            // atender_peticiones_cpu(fd_cliente);
            break;

        case HANDSHAKE_STICK:
            // Para el Stick, el enunciado dice que debe informar su tamaño
            uint32_t tamanio_stick = recibir_tamanio(fd_cliente);
            log_info(memoria_logger, "## Memory Stick de %u bytes Conectada", tamanio_stick);
            registrar_stick(fd_cliente, tamanio_stick);
            break;

        default:
            log_error(memoria_logger, "Intento de conexión con protocolo desconocido.");
            close(fd_cliente);
            break;
    }

    return NULL;
}