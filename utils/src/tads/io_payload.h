#ifndef TADS_IO_PAYLOAD_H_
#define TADS_IO_PAYLOAD_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <tads/buffer.h>


typedef enum {
    IO_TIPO_STDIN = 0,
    IO_TIPO_STDOUT = 1,
    IO_TIPO_SLEEP = 2,
    IO_TIPO_INVALIDO = -1
} t_tipo_interfaz_io;

typedef struct {
    t_tipo_interfaz_io tipo;
} t_io_registro;

typedef struct {
    uint32_t pid;
    uint32_t tiempo_ms;
} t_io_sleep;

typedef struct {
    uint32_t pid;
    uint32_t cantidad;
} t_io_stdin_request;

typedef struct {
    uint32_t pid;
    uint32_t cantidad;
    char* contenido;
} t_io_stdout_request;

typedef struct {
    uint32_t pid;
    uint32_t cantidad;
    char* contenido;
} t_io_stdin_response;

typedef struct {
    uint32_t pid;
} t_io_fin;

t_io_registro* io_registro_create(t_tipo_interfaz_io tipo);
void io_registro_destroy(t_io_registro* payload);
t_buffer* io_registro_serializar(t_io_registro* payload);
t_io_registro* io_registro_deserializar(t_buffer* buffer);

t_io_sleep* io_sleep_create(uint32_t pid, uint32_t tiempo_ms);
void io_sleep_destroy(t_io_sleep* payload);
t_buffer* io_sleep_serializar(t_io_sleep* payload);
t_io_sleep* io_sleep_deserializar(t_buffer* buffer);

t_io_stdin_request* io_stdin_request_create(uint32_t pid, uint32_t cantidad);
void io_stdin_request_destroy(t_io_stdin_request* payload);
t_buffer* io_stdin_request_serializar(t_io_stdin_request* payload);
t_io_stdin_request* io_stdin_request_deserializar(t_buffer* buffer);

t_io_stdout_request* io_stdout_request_create(uint32_t pid, uint32_t cantidad, char* contenido);
void io_stdout_request_destroy(t_io_stdout_request* payload);
t_buffer* io_stdout_request_serializar(t_io_stdout_request* payload);
t_io_stdout_request* io_stdout_request_deserializar(t_buffer* buffer);

t_io_stdin_response* io_stdin_response_create(uint32_t pid, uint32_t cantidad, char* contenido);
void io_stdin_response_destroy(t_io_stdin_response* payload);
t_buffer* io_stdin_response_serializar(t_io_stdin_response* payload);
t_io_stdin_response* io_stdin_response_deserializar(t_buffer* buffer);

t_io_fin* io_fin_create(uint32_t pid);
void io_fin_destroy(t_io_fin* payload);
t_buffer* io_fin_serializar(t_io_fin* payload);
t_io_fin* io_fin_deserializar(t_buffer* buffer);

#endif