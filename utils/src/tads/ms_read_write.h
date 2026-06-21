#ifndef TADS_MS_READ_WRITE_H
#define TADS_MS_READ_WRITE_H

#include <stdint.h>
#include "tads/buffer.h"

typedef struct {
    uint32_t direccion_fisica_local;
    uint32_t tamanio_a_leer_local;
} ms_request_read;

typedef struct {
    char* datos_leidos;
    uint32_t tamanio_leido;
} ms_response_read;

typedef struct {
    uint32_t direccion_fisica_local;
    uint32_t tamanio_a_escribir_local;
    char* datos_a_escribir;
} ms_request_write;

typedef struct {
    uint32_t resultado; // 0 si se escribió correctamente, -1 si hubo error
} ms_response_write;

ms_request_read* request_read_create(uint32_t direccion_fisica_local, uint32_t tamanio_a_leer_local);
ms_request_read* request_read_deserializar(t_buffer* buffer);
t_buffer*        request_read_serializar(ms_request_read* request);
void             request_read_destroy(ms_request_read* request);

ms_response_read* response_read_create(char* datos_leidos, uint32_t tamanio_leido);
ms_response_read* response_read_deserializar(t_buffer* buffer);
t_buffer*         response_read_serializar(ms_response_read* response);
void              response_read_destroy(ms_response_read* response);

ms_request_write* request_write_create(uint32_t direccion_fisica_local, uint32_t tamanio_a_escribir_local, char* datos_a_escribir);
ms_request_write* request_write_deserializar(t_buffer* buffer);
t_buffer*         request_write_serializar(ms_request_write* request);
void              request_write_destroy(ms_request_write* request);

ms_response_write* response_write_create(uint32_t resultado);
ms_response_write* response_write_deserializar(t_buffer* buffer);
t_buffer*          response_write_serializar(ms_response_write* response);
void               response_write_destroy(ms_response_write* response);

#endif