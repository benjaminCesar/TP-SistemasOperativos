#ifndef TADS_notificacion_STICK_H
#define TADS_notificacion_STICK_H

#include <stdint.h>
#include "tads/buffer.h"

// NOTIFICACION STICK
typedef struct {
    uint32_t id;
    uint32_t tamanio;
} t_notificacion_stick;

t_notificacion_stick* notificacion_stick_create(uint32_t id, uint32_t tamanio);
t_notificacion_stick* notificacion_stick_deserializar(t_buffer* buffer);
t_buffer* notificacion_stick_serializar(t_notificacion_stick* t);
void notificacion_stick_destroy(t_notificacion_stick* t);

#endif