#include "../include/comunicaciones.h"

void* atender_nuevo_cliente(void* fd_cliente_ptr) {
    int fd_cliente = *(int*) fd_cliente_ptr;
    free(fd_cliente_ptr);

    t_paquete* paquete = paquete_recv(fd_cliente);
    if (paquete == NULL) {          
        close(fd_cliente);
        return NULL;
    }

    if (paquete->codigo_operacion != HANDSHAKE) {
        log_error(logger, "Conexión con protocolo desconocido.");
        close(fd_cliente);
        paquete_destroy(paquete);
        return NULL;
    }

    t_handshake* handshake = handshake_deserializar(paquete->buffer);

    switch (handshake->codigo_modulo) {

        case KERNEL_SCHEDULER:{
            fd_kernel_scheduler = fd_cliente;
            paquete_destroy(paquete);
            uint8_t respuesta = 1;
            send(fd_cliente, &respuesta, sizeof(uint8_t), 0);
            log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_cliente);
            int* fd_ptr = malloc(sizeof(int));
            *fd_ptr = fd_cliente;
            pthread_t hilo;
            pthread_create(&hilo, NULL, atender_memoria_scheduler, fd_ptr);
            pthread_detach(hilo);
            break;
        }

        case CPU:{
            paquete_destroy(paquete);
            uint8_t respuesta = 1;
            send(fd_cliente, &respuesta, sizeof(uint8_t), 0);
            log_info(logger, "## CPU Conectada - FD del socket: %d", fd_cliente);
            int* fd_ptr = malloc(sizeof(int));
            *fd_ptr = fd_cliente;
            pthread_t hilo;
            pthread_create(&hilo, NULL, atender_peticiones_cpu, fd_ptr);
            pthread_detach(hilo);
            break;
        }

        case MEMORY_STICK:{
            uint32_t tamanio = buffer_read_uint32(paquete->buffer);
            paquete_destroy(paquete);
            registrar_stick(fd_cliente, tamanio);
            uint8_t respuesta = 1;
            send(fd_cliente, &respuesta, sizeof(uint8_t), 0);
            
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
        }

        case SWAP:{
            fd_swap = fd_cliente;
            buffer_read(paquete->buffer, &swap_block_size, sizeof(int));
            buffer_read(paquete->buffer, &swap_tam_total, sizeof(int));
            paquete_destroy(paquete);
            uint8_t respuesta = 1;
            send(fd_cliente, &respuesta, sizeof(uint8_t), 0);
            log_info(logger, "## SWAP Conectada - FD: %d - Block size: %d - Tam total: %d", fd_swap, swap_block_size, swap_tam_total);
            break;
        }

        default:
            log_error(logger, "Módulo desconocido intentó conectarse.");
            close(fd_cliente);
            break;
    }

    handshake_destroy(handshake);
    return NULL;
}