#include <tads/io_payload.h>

t_io_registro* io_registro_create(t_tipo_interfaz_io tipo) {
    t_io_registro* payload = malloc(sizeof(t_io_registro));
    payload->tipo = tipo;
    return payload;
}

void io_registro_destroy(t_io_registro* payload) {
    free(payload);
}

t_buffer* io_registro_serializar(t_io_registro* payload) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, (uint32_t) payload->tipo);
    return buffer;
}

t_io_registro* io_registro_deserializar(t_buffer* buffer) {
    return io_registro_create((t_tipo_interfaz_io) buffer_read_uint32(buffer));
}

t_io_sleep* io_sleep_create(uint32_t pid, uint32_t tiempo_ms) {
    t_io_sleep* payload = malloc(sizeof(t_io_sleep));
    payload->pid = pid;
    payload->tiempo_ms = tiempo_ms;
    return payload;
}

void io_sleep_destroy(t_io_sleep* payload) {
    free(payload);
}

t_buffer* io_sleep_serializar(t_io_sleep* payload) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t) * 2);
    buffer_add_uint32(buffer, payload->pid);
    buffer_add_uint32(buffer, payload->tiempo_ms);
    return buffer;
}

t_io_sleep* io_sleep_deserializar(t_buffer* buffer) {
    uint32_t pid = buffer_read_uint32(buffer);
    uint32_t tiempo_ms = buffer_read_uint32(buffer);
    return io_sleep_create(pid, tiempo_ms);
}

t_io_stdin_request* io_stdin_request_create(uint32_t pid, uint32_t cantidad) {
    t_io_stdin_request* payload = malloc(sizeof(t_io_stdin_request));
    payload->pid = pid;
    payload->cantidad = cantidad;
    return payload;
}

void io_stdin_request_destroy(t_io_stdin_request* payload) {
    free(payload);
}

t_buffer* io_stdin_request_serializar(t_io_stdin_request* payload) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t) * 2);
    buffer_add_uint32(buffer, payload->pid);
    buffer_add_uint32(buffer, payload->cantidad);
    return buffer;
}

t_io_stdin_request* io_stdin_request_deserializar(t_buffer* buffer) {
    uint32_t pid = buffer_read_uint32(buffer);
    uint32_t cantidad = buffer_read_uint32(buffer);
    return io_stdin_request_create(pid, cantidad);
}

t_io_stdout_request* io_stdout_request_create(uint32_t pid, uint32_t cantidad, char* contenido) {
    t_io_stdout_request* payload = malloc(sizeof(t_io_stdout_request));
    payload->pid = pid;
    payload->cantidad = cantidad;
    payload->contenido = malloc(cantidad + 1);
    memcpy(payload->contenido, contenido, cantidad);
    payload->contenido[cantidad] = '\0';
    return payload;
}

void io_stdout_request_destroy(t_io_stdout_request* payload) {
    free(payload->contenido);
    free(payload);
}

t_buffer* io_stdout_request_serializar(t_io_stdout_request* payload) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t) * 2 + payload->cantidad);
    buffer_add_uint32(buffer, payload->pid);
    buffer_add_uint32(buffer, payload->cantidad);
    buffer_add(buffer, payload->contenido, payload->cantidad);
    return buffer;
}

t_io_stdout_request* io_stdout_request_deserializar(t_buffer* buffer) {
    uint32_t pid = buffer_read_uint32(buffer);
    uint32_t cantidad = buffer_read_uint32(buffer);

    char* contenido = malloc(cantidad + 1);
    buffer_read(buffer, contenido, cantidad);
    contenido[cantidad] = '\0';

    t_io_stdout_request* payload = io_stdout_request_create(pid, cantidad, contenido);
    free(contenido);

    return payload;
}

t_io_stdin_response* io_stdin_response_create(uint32_t pid, uint32_t cantidad, char* contenido) {
    t_io_stdin_response* payload = malloc(sizeof(t_io_stdin_response));
    payload->pid = pid;
    payload->cantidad = cantidad;
    payload->contenido = malloc(cantidad);
    memcpy(payload->contenido, contenido, cantidad);
    return payload;
}

void io_stdin_response_destroy(t_io_stdin_response* payload) {
    free(payload->contenido);
    free(payload);
}

t_buffer* io_stdin_response_serializar(t_io_stdin_response* payload) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t) * 2 + payload->cantidad);
    buffer_add_uint32(buffer, payload->pid);
    buffer_add_uint32(buffer, payload->cantidad);
    buffer_add(buffer, payload->contenido, payload->cantidad);
    return buffer;
}

t_io_stdin_response* io_stdin_response_deserializar(t_buffer* buffer) {
    uint32_t pid = buffer_read_uint32(buffer);
    uint32_t cantidad = buffer_read_uint32(buffer);

    char* contenido = malloc(cantidad);
    buffer_read(buffer, contenido, cantidad);

    t_io_stdin_response* payload = io_stdin_response_create(pid, cantidad, contenido);
    free(contenido);

    return payload;
}

t_io_fin* io_fin_create(uint32_t pid) {
    t_io_fin* payload = malloc(sizeof(t_io_fin));
    payload->pid = pid;
    return payload;
}

void io_fin_destroy(t_io_fin* payload) {
    free(payload);
}

t_buffer* io_fin_serializar(t_io_fin* payload) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, payload->pid);
    return buffer;
}

t_io_fin* io_fin_deserializar(t_buffer* buffer) {
    return io_fin_create(buffer_read_uint32(buffer));
}