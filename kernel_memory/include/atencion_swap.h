#ifndef KM_ATENCION_SWAP_H_
#define KM_ATENCION_SWAP_H_

#include <stdbool.h>
#include <stdint.h>

#include "globals.h"

#include <tads/operaciones_km_swap.h>

/*
 * Completa el handshake con SWAP y recibe:
 * - Tamaño total de SWAP.
 * - Tamaño de bloque.
 *
 * Si devuelve true, la conexión queda almacenada globalmente
 * en fd_swap.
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