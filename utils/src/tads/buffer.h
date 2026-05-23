/* example def:
#ifndef CONEXIONES_SERVIDOR_H_
#define CONEXIONES_SERVIDOR_H_
*/
#ifndef TADS_BUFFER_H_
#define TADS_BUFFER_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

// escribir definiciones aqui
typedef struct {
    uint32_t size; // Tamaño del payload
    uint32_t offset; // Desplazamiento dentro del payload
    void* stream; // Payload
} t_buffer;

t_buffer *buffer_create(uint32_t size);
void buffer_destroy(t_buffer *buffer);
void buffer_add(t_buffer *buffer, void *data, uint32_t size);
void buffer_read(t_buffer *buffer, void *data, uint32_t size);
void buffer_add_uint32(t_buffer *buffer, uint32_t data);
uint32_t buffer_read_uint32(t_buffer *buffer);
void buffer_add_uint8(t_buffer *buffer, uint8_t data);
uint8_t buffer_read_uint8(t_buffer *buffer);
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string); // length es strlen(string), se transmite el '\0'
char *buffer_read_string(t_buffer *buffer, uint32_t *length); // devuelve un string terminado en '\0'

#endif