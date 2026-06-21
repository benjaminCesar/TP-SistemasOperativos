#ifndef KM_ATENCION_SWAP_H_
#define KM_ATENCION_SWAP_H_

#include "gestion_memoria.h"
#include <stdbool.h>
#include <stdint.h>

/*
 * Completa el handshake con SWAP y recibe:
 * - Tamaño total de SWAP.
 * - Tamaño de bloque.
 *
 */
bool atender_swap(int conexion_swap);

/*
 * Escribe exactamente un bloque en SWAP.
 *
 * El buffer datos debe tener swap_block_size bytes.
 */
bool swap_escribir_bloque(
    uint32_t numero_bloque,
    const void* datos
);

/*
 * Lee exactamente un bloque desde SWAP.
 *
 * El buffer destino debe tener espacio para swap_block_size bytes.
 */
bool swap_leer_bloque(
    uint32_t numero_bloque,
    void* destino
);

#endif