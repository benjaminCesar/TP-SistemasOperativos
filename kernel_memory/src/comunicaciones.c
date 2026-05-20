#include "../include/comunicaciones.h"

void* atender_nuevo_cliente(void* fd_cliente_ptr) {
    int fd_cliente = *(int*) fd_cliente_ptr;
    free(fd_cliente_ptr);

    t_paquete* paquete = paquete_recv(fd_cliente);

    if (paquete->codigo_operacion != HANDSHAKE) {
        log_error(logger, "Conexión con protocolo desconocido.");
        close(fd_cliente);
        paquete_destroy(paquete);
        return NULL;
    }
    uint32_t tamanio = buffer_read_uint32(paquete->buffer);

    t_handshake* handshake = handshake_deserializar(paquete->buffer);
    paquete_destroy(paquete);

    switch (handshake->codigo_modulo) {
        case KERNEL_SCHEDULER:
            log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_cliente);
            //atender_peticiones_scheduler(fd_cliente);
            break;

        case CPU:
            log_info(logger, "## CPU Conectada - FD del socket: %d", fd_cliente);
            //atender_peticiones_cpu(fd_cliente);
            break;

        case MEMORY_STICK:
            registrar_stick(fd_cliente, tamanio);
            
            // Mantener conexión y detectar desconexión
            while (1) {
                t_paquete* msg = paquete_recv(fd_cliente);
                if (msg == NULL) {
                    desconectar_stick(fd_cliente);
                    break;
                }
                paquete_destroy(msg);
            }
            break;

        case SWAP:
            log_info(logger, "## SWAP Conectada - FD del socket: %d", fd_cliente);
            break;

        default:
            log_error(logger, "Módulo desconocido intentó conectarse.");
            close(fd_cliente);
            break;
    }

    handshake_destroy(handshake);
    return NULL;
}