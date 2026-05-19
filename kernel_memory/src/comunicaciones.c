#include "../include/comunicaciones.h"

void* atender_nuevo_cliente(void* fd_cliente_ptr) {
    int fd_cliente = *(int*) fd_cliente_ptr;
    free(fd_cliente_ptr);

    t_paquete* paquete = paquete_recv(fd_cliente);

    if (paquete->codigo_operacion != HANDSHAKE) {
        log_error(memoria_logger, "Conexión con protocolo desconocido.");
        close(fd_cliente);
        paquete_destroy(paquete);
        return NULL;
    }

    t_handshake* handshake = handshake_deserializar(paquete->buffer);
    paquete_destroy(paquete);

    switch (handshake->codigo_modulo) {
        case KERNEL_SCHEDULER:
            log_info(memoria_logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_cliente);
            // atender_peticiones_scheduler(fd_cliente);
            break;

        case CPU:
            log_info(memoria_logger, "## CPU Conectada - FD del socket: %d", fd_cliente);
            // atender_peticiones_cpu(fd_cliente);
            break;

        case MEMORY_STICK:
            // El stick manda su tamaño en el mismo handshake o en un paquete aparte?
            // Por ahora recibimos_tamanio como teníamos
            uint32_t tamanio_stick = recibir_tamanio(fd_cliente);
            log_info(memoria_logger, "## Memory Stick de %u bytes Conectada", tamanio_stick);
            registrar_stick(fd_cliente, tamanio_stick);
            break;

        case SWAP:
            log_info(memoria_logger, "## SWAP Conectada - FD del socket: %d", fd_cliente);
            break;

        default:
            log_error(memoria_logger, "Módulo desconocido intentó conectarse.");
            close(fd_cliente);
            break;
    }

    handshake_destroy(handshake);
    return NULL;
}