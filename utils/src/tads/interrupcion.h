#ifndef TADS_INTERRUPCION_H_
#define TADS_INTERRUPCION_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include "tads/buffer.h"

typedef enum {
    FIN_QUANTUM,
    DESALOJO_PRIORIDAD,
    DESALOJO_COMPACTACION,

    // Motivos de interrupcion propios de la CPU. Creo que no los envia Kernel_Scheduler
    SEG_FAULT,
    INTRP_SYSCALL,
} t_codigo_interrupcion;

typedef struct {
    uint32_t pid;
    t_codigo_interrupcion codigo;
    char* motivo;
} t_interrupcion;

t_interrupcion *interrupcion_create(uint32_t pid,t_codigo_interrupcion codigo, char* motivo);
void interrupcion_destroy(t_interrupcion *interrupcion);
t_buffer *interrupcion_serializar(t_interrupcion *interrupcion);
t_interrupcion *interrupcion_deserializar(t_buffer *buffer);

#endif