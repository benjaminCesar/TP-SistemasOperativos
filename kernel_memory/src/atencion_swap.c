#include "../include/atencion_swap.h"

void atender_swap(int fd_swap) {
	uint8_t respuesta = 1;
	send(fd_swap, &respuesta, sizeof(uint8_t), 0);

    t_paquete* paquete = paquete_recv(fd_swap);
    if (paquete == NULL) {
        log_error(logger, "SWAP se desconectó antes de registrarse");
        return;
    }
    if (paquete->codigo_operacion != REGISTRAR_SWAP) {
        log_error(logger, "SWAP mandó código inesperado en registro: %d", paquete->codigo_operacion);
        paquete_destroy(paquete);
        return;
    }

    t_registrar_swap* reg = registrar_swap_deserializar(paquete->buffer);
    paquete_destroy(paquete);

    // Guardar globales bajo mutex
    pthread_mutex_lock(&mutex_fd_swap);
    fd_swap           = fd_swap;
    swap_block_size   = reg->tamanio_bloque;
    swap_tam_total    = reg->tamanio_total;
    swap_cant_bloques = reg->tamanio_total / reg->tamanio_bloque;
    pthread_mutex_unlock(&mutex_fd_swap);

    inicializar_bloques_swap(swap_cant_bloques);

    log_info(logger, "## SWAP registrado: %u bytes totales, %u bloques de %u bytes", swap_tam_total, swap_cant_bloques, swap_block_size);

    registrar_swap_destroy(reg);

    // Sin watchdog: la desconexión se detecta en leer_bloque_de_swap /
    // escribir_bloque_en_swap cuando paquete_recv devuelve NULL.
}
