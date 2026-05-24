#ifndef TADS_PETICION_INSTRUCCION_H_
#define TADS_PETICION_INSTRUCCION_H_

#include <stdint.h>
#include "tads/buffer.h"

typedef struct {
    uint32_t pid;
    uint32_t PC;
} t_peticion_instruccion;

t_peticion_instruccion* peticion_instruccion_create(uint32_t pid, uint32_t PC);
void peticion_instruccion_destroy(t_peticion_instruccion* peticion);
t_buffer* peticion_instruccion_serializar(t_peticion_instruccion* peticion);
t_peticion_instruccion* peticion_instruccion_deserializar(t_buffer* buffer);

#endif