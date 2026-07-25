#ifndef TADS_OPERACIONES_MS_H
#define TADS_OPERACIONES_MS_H

#include <stdint.h>
#include "tads/buffer.h"

// REGISTRAR STICK
typedef struct {
    uint32_t tamanio;
    char* ip;
    char* puerto;
} t_registrar_stick;

t_registrar_stick* registrar_stick_create(uint32_t tamanio, char* ip, char* puerto);
t_registrar_stick* registrar_stick_deserializar(t_buffer* buffer);
t_buffer* registrar_stick_serializar(t_registrar_stick* t);
void registrar_stick_destroy(t_registrar_stick* t);

// LEER STICK
typedef struct {
    uint32_t dir_fisica;
    uint32_t tamanio;
} t_leer_stick;

t_leer_stick* leer_stick_create(uint32_t dir_fisica, uint32_t tamanio);
t_leer_stick* leer_stick_deserializar(t_buffer* buffer);
t_buffer*     leer_stick_serializar(t_leer_stick* t);
void          leer_stick_destroy(t_leer_stick* t);

// ESCRIBIR STICK
typedef struct {
    uint32_t dir_fisica;
    uint32_t tamanio;
    void*    datos;
} t_escribir_stick;

t_escribir_stick* escribir_stick_create(uint32_t dir_fisica, uint32_t tamanio, void* datos);
t_escribir_stick* escribir_stick_deserializar(t_buffer* buffer);
t_buffer*         escribir_stick_serializar(t_escribir_stick* t);
void              escribir_stick_destroy(t_escribir_stick* t);

#endif