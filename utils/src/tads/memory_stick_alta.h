#ifndef TADS_MEMORY_STICK_ALTA_H_
#define TADS_MEMORY_STICK_ALTA_H_

#include <stdint.h>
#include "tads/buffer.h"

typedef struct {
    uint32_t base;
    uint32_t tamanio;
    char* puerto;
    char* ip;
} t_memory_stick_alta;

t_memory_stick_alta *memory_stick_alta_create(uint32_t base, uint32_t tamanio, char* puerto, char* ip);
void memory_stick_alta_destroy(t_memory_stick_alta *memory_stick_alta);
t_buffer *memory_stick_alta_serializar(t_memory_stick_alta *memory_stick_alta);
t_memory_stick_alta *memory_stick_alta_deserializar(t_buffer *buffer);

#endif