#ifndef TADS_PETICION_CONTEXTO_H_
#define TADS_PETICION_CONTEXTO_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include "tads/buffer.h"

typedef struct {
    uint32_t pid;
} t_peticion_contexto;

t_peticion_contexto* peticion_contexto_create(uint32_t pid);
void peticion_contexto_destroy(t_peticion_contexto* peticion_contexto);
t_buffer* peticion_contexto_serializar(t_peticion_contexto* peticion_contexto);
t_peticion_contexto* peticion_contexto_deserializar(t_buffer* buffer);

#endif