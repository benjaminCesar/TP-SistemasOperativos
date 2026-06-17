#ifndef OPERACIONES_KM_SWAP_H_
#define OPERACIONES_KM_SWAP_H_

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "buffer.h"

/*
 * Información inicial enviada por SWAP a Kernel Memory.
 *
 * Kernel Memory necesita conocer:
 * - Tamaño total del archivo de SWAP.
 * - Tamaño de cada bloque.
 */
typedef struct {
    uint32_t tamanio_total;
    uint32_t tamanio_bloque;
} t_registrar_swap;

/*
 * Pedido de lectura de un bloque.
 */
typedef struct {
    uint32_t numero_bloque;
} t_leer_bloque_swap;

/*
 * Pedido de escritura de un bloque.
 *
 * El campo tamanio debería coincidir siempre con BLOCK_SIZE.
 */
typedef struct {
    uint32_t numero_bloque;
    uint32_t tamanio;
    void* datos;
} t_escribir_bloque_swap;

/*
 * Respuesta genérica de SWAP.
 *
 * Para escritura:
 * - exitoso = true/false
 * - tamanio = 0
 * - datos = NULL
 *
 * Para lectura:
 * - exitoso = true/false
 * - tamanio = BLOCK_SIZE
 * - datos = contenido del bloque
 */
typedef struct {
    bool exitoso;
    uint32_t tamanio;
    void* datos;
} t_respuesta_swap;


/* Registro inicial */

t_registrar_swap* registrar_swap_create(
    uint32_t tamanio_total,
    uint32_t tamanio_bloque
);

t_buffer* registrar_swap_serializar(
    const t_registrar_swap* registro
);

t_registrar_swap* registrar_swap_deserializar(
    t_buffer* buffer
);

void registrar_swap_destroy(
    t_registrar_swap* registro
);


/* Lectura de bloque */

t_leer_bloque_swap* leer_bloque_swap_create(
    uint32_t numero_bloque
);

t_buffer* leer_bloque_swap_serializar(
    const t_leer_bloque_swap* operacion
);

t_leer_bloque_swap* leer_bloque_swap_deserializar(
    t_buffer* buffer
);

void leer_bloque_swap_destroy(
    t_leer_bloque_swap* operacion
);


/* Escritura de bloque */

t_escribir_bloque_swap* escribir_bloque_swap_create(
    uint32_t numero_bloque,
    uint32_t tamanio,
    const void* datos
);

t_buffer* escribir_bloque_swap_serializar(
    const t_escribir_bloque_swap* operacion
);

t_escribir_bloque_swap* escribir_bloque_swap_deserializar(
    t_buffer* buffer
);

void escribir_bloque_swap_destroy(
    t_escribir_bloque_swap* operacion
);


/* Respuesta */

t_respuesta_swap* respuesta_swap_create(
    bool exitoso,
    uint32_t tamanio,
    const void* datos
);

t_buffer* respuesta_swap_serializar(
    const t_respuesta_swap* respuesta
);

t_respuesta_swap* respuesta_swap_deserializar(
    t_buffer* buffer
);

void respuesta_swap_destroy(
    t_respuesta_swap* respuesta
);

#endif