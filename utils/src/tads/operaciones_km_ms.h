#ifndef TADS_OPERACIONES_MS_H
#define TADS_OPERACIONES_MS_H

#include <stdint.h>
#include "tads/buffer.h"

// REGISTRAR STICK
typedef struct {
    uint32_t tamanio;
} t_registrar_stick;

t_registrar_stick* registrar_stick_create(uint32_t tamanio);
t_registrar_stick* registrar_stick_deserializar(t_buffer* buffer);
t_buffer* registrar_stick_serializar(t_registrar_stick* t);
void registrar_stick_destroy(t_registrar_stick* t);

#endif