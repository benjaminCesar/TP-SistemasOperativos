#ifndef TADS_INSTRUCCION_A_INTERPRETAR_H_
#define TADS_INSTRUCCION_A_INTERPRETAR_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "tads/buffer.h"

typedef struct {
    char* instruccion;
} t_instruccion_a_interpretar;

t_instruccion_a_interpretar *instruccion_a_interpretar_create(const char *instruccion);
void instruccion_a_interpretar_destroy(t_instruccion_a_interpretar *instruccion);
t_buffer *instruccion_a_interpretar_serializar(t_instruccion_a_interpretar *instruccion);
t_instruccion_a_interpretar *instruccion_a_interpretar_deserializar(t_buffer *buffer);

#endif