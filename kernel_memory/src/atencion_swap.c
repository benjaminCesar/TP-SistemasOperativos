#include "../include/atencion_swap.h"

bool atender_swap(int fd_sw) {
    uint8_t respuesta = 1;
    send(fd_sw, &respuesta, sizeof(uint8_t), 0);

    t_paquete* paquete = paquete_recv(fd_sw);
    if (paquete == NULL) return false;
    
    if (paquete->codigo_operacion != REGISTRAR_SWAP) {
        log_error(logger, "SWAP mandó código inesperado: %d", paquete->codigo_operacion);
        paquete_destroy(paquete);
        return false;
    }

    t_registrar_swap* reg = registrar_swap_deserializar(paquete->buffer);
    paquete_destroy(paquete);
    if (reg == NULL) {
        log_error(logger, "No se pudo deserializar el registro de SWAP");
        return false;
    }

    bool geometria_valida = reg->tamanio_bloque > 0 &&
                            reg->tamanio_total > 0 &&
                            reg->tamanio_total % reg->tamanio_bloque == 0;
    if (!geometria_valida) {
        log_error(logger, "Geometría de SWAP inválida: total=%u bloque=%u",
                  reg->tamanio_total, reg->tamanio_bloque);
        registrar_swap_destroy(reg);
        return false;
    }

    pthread_mutex_lock(&mutex_fd_swap);
    if (fd_swap != -1 && fd_swap != fd_sw) {
        pthread_mutex_unlock(&mutex_fd_swap);
        log_warning(logger, "Se rechazó una segunda conexión de SWAP");
        registrar_swap_destroy(reg);
        return false;
    }
    fd_swap           = fd_sw;
    swap_block_size   = reg->tamanio_bloque;
    swap_tam_total    = reg->tamanio_total;
    swap_cant_bloques = reg->tamanio_total / reg->tamanio_bloque;
    pthread_mutex_unlock(&mutex_fd_swap);

    inicializar_bloques_swap(swap_cant_bloques);

    log_info(logger, "## SWAP registrado: %u bytes totales, %u bloques de %u bytes", swap_tam_total, swap_cant_bloques, swap_block_size);
	
    registrar_swap_destroy(reg);

    return true;  // No cerrar: fd_sw ahora vive en fd_swap
    // Sin watchdog: la desconexión se detecta en leer_bloque_de_swap / escribir_bloque_en_swap cuando paquete_recv devuelve NULL.
}

/*
 * SWAP utiliza una única conexión.
 *
 * El mutex evita que dos hilos de Kernel Memory envíen operaciones
 * simultáneamente y terminen mezclando pedidos y respuestas.
 */
// static pthread_mutex_t mutex_swap = PTHREAD_MUTEX_INITIALIZER;

/*
 * Envía una operación a SWAP y espera una respuesta.
 *
 * Debe ejecutarse bajo exclusión mutua porque el socket es compartido.
 */
// static bool enviar_y_recibir(t_paquete* pedido, t_respuesta_swap** respuesta) {
//     if (pedido == NULL || respuesta == NULL) {
//         return false;
//     }

//     *respuesta = NULL;

//     bool exitoso = false;

//     pthread_mutex_lock(&mutex_swap);

//     if (fd_swap < 0) {
//         log_error(logger, "No hay un módulo SWAP conectado");
//         goto fin;
//     }

//     if (paquete_send(pedido, fd_swap) <= 0) {
//         log_error(logger, "No se pudo enviar una operación a SWAP");
//         goto fin;
//     }

//     t_paquete* paquete_respuesta = paquete_recv(fd_swap);

//     if (paquete_respuesta == NULL) {
//         log_error(logger, "SWAP se desconectó durante una operación");

//         close(fd_swap);
//         fd_swap = -1;

//         goto fin;
//     }

//     if (paquete_respuesta->codigo_operacion != RESPUESTA_SWAP) {
//         log_error(logger, "SWAP respondió un código inesperado: %d", paquete_respuesta->codigo_operacion);

//         paquete_destroy(paquete_respuesta);
//         goto fin;
//     }

//     *respuesta = respuesta_swap_deserializar(paquete_respuesta->buffer);

//     paquete_destroy(paquete_respuesta);

//     exitoso = *respuesta != NULL;

// fin:
//     pthread_mutex_unlock(&mutex_swap);

//     return exitoso;
// }

// /*
//  * Atiende la conexión inicial de SWAP.
//  */
// bool atender_swap(int conexion_swap) {
//     /*
//      * Solo admitimos una instancia de SWAP.
//      */
//     uint8_t respuesta_handshake = fd_swap < 0 ? 1 : 0;

//     if (send(conexion_swap, &respuesta_handshake, sizeof(uint8_t), 0) <= 0) {
//         return false;
//     }

//     if (respuesta_handshake == 0) {
//         log_warning(logger, "Se rechazó una segunda conexión de SWAP");
//         return false;
//     }

//     /*
//      * Después del handshake, SWAP debe informar su geometría.
//      */
//     t_paquete* paquete = paquete_recv(conexion_swap);

//     if (paquete == NULL) {
//         log_error(logger, "SWAP se desconectó antes de informar su geometría");
//         return false;
//     }

//     if (paquete->codigo_operacion != REGISTRAR_SWAP) {
//         log_error(logger, "SWAP no informó correctamente su geometría");

//         paquete_destroy(paquete);
//         return false;
//     }

//     t_registrar_swap* registro = registrar_swap_deserializar(paquete->buffer);

//     paquete_destroy(paquete);

//     if (registro == NULL) {
//         log_error(logger, "No se pudo deserializar la geometría de SWAP");
//         return false;
//     }

//     bool geometria_valida = registro->tamanio_bloque > 0 &&
//                             registro->tamanio_total > 0 &&
//                             registro->tamanio_total % registro->tamanio_bloque == 0;

//     if (!geometria_valida) {
//         log_error(logger, "Geometría de SWAP inválida");

//         registrar_swap_destroy(registro);
//         return false;
//     }

//     fd_swap = conexion_swap;
//     swap_tam_total = (int) registro->tamanio_total;
//     swap_block_size = (int) registro->tamanio_bloque;

//     registrar_swap_destroy(registro);

//     log_debug(logger, "SWAP registrado: %d bytes totales, bloques de %d bytes", swap_tam_total, swap_block_size);

//     return true;
// }

// /*
//  * Escribe un bloque completo en SWAP.
//  */
// bool swap_escribir_bloque(uint32_t numero_bloque, const void* datos) {
//     if (datos == NULL || swap_block_size <= 0 || fd_swap < 0) {
//         return false;
//     }

//     t_escribir_bloque_swap* operacion = escribir_bloque_swap_create(numero_bloque, (uint32_t) swap_block_size, datos);

//     if (operacion == NULL) {
//         return false;
//     }

//     t_buffer* buffer = escribir_bloque_swap_serializar(operacion);

//     escribir_bloque_swap_destroy(operacion);

//     if (buffer == NULL) {
//         return false;
//     }

//     t_paquete* paquete = paquete_create(ESCRIBIR_BLOQUE_SWAP, buffer);

//     if (paquete == NULL) {
//         buffer_destroy(buffer);
//         return false;
//     }

//     t_respuesta_swap* respuesta = NULL;
//     bool recibida = enviar_y_recibir(paquete, &respuesta);

//     paquete_destroy(paquete);

//     bool exitoso = recibida &&
//                    respuesta != NULL &&
//                    respuesta->exitoso &&
//                    respuesta->tamanio == 0;

//     respuesta_swap_destroy(respuesta);

//     return exitoso;
// }

// /*
//  * Lee un bloque completo desde SWAP.
//  */
// bool swap_leer_bloque(uint32_t numero_bloque, void* destino) {
//     if (destino == NULL || swap_block_size <= 0 || fd_swap < 0) {
//         return false;
//     }

//     t_leer_bloque_swap* operacion = leer_bloque_swap_create(numero_bloque);

//     if (operacion == NULL) {
//         return false;
//     }

//     t_buffer* buffer = leer_bloque_swap_serializar(operacion);

//     leer_bloque_swap_destroy(operacion);

//     if (buffer == NULL) {
//         return false;
//     }

//     t_paquete* paquete = paquete_create(LEER_BLOQUE_SWAP, buffer);

//     if (paquete == NULL) {
//         buffer_destroy(buffer);
//         return false;
//     }

//     t_respuesta_swap* respuesta = NULL;
//     bool recibida = enviar_y_recibir(paquete, &respuesta);

//     paquete_destroy(paquete);

//     bool exitoso = recibida &&
//                    respuesta != NULL &&
//                    respuesta->exitoso &&
//                    respuesta->tamanio == (uint32_t) swap_block_size &&
//                    respuesta->datos != NULL;

//     if (exitoso) {
//         memcpy(destino, respuesta->datos, respuesta->tamanio);
//     }

//     respuesta_swap_destroy(respuesta);

//     return exitoso;
// }