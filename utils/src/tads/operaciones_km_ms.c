#include "tads/operaciones_km_ms.h"

// ─────────────────────────────────────────────
// REGISTRAR STICK
// ─────────────────────────────────────────────

t_registrar_stick* registrar_stick_create(uint32_t tamanio, const char* ip, const char* puerto) {
    t_registrar_stick* t = malloc(sizeof(t_registrar_stick));
    t->tamanio = tamanio;
    t->ip = strdup(ip);
    t->puerto = strdup(puerto);
    return t;
}

t_registrar_stick* registrar_stick_deserializar(t_buffer* buffer) {
    uint32_t tamanio = buffer_read_uint32(buffer);
    uint32_t ip_len;
    char* ip = buffer_read_string(buffer, &ip_len);
    uint32_t puerto_len;
    char* puerto = buffer_read_string(buffer, &puerto_len);

    t_registrar_stick* t = registrar_stick_create(tamanio, ip, puerto);
    free(ip);
    free(puerto);
    return t;
}

t_buffer* registrar_stick_serializar(t_registrar_stick* t) {
    uint32_t size = sizeof(uint32_t)
                  + sizeof(uint32_t) + strlen(t->ip) + 1
                  + sizeof(uint32_t) + strlen(t->puerto) + 1;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->tamanio);
    buffer_add_string(buffer, strlen(t->ip), t->ip);
    buffer_add_string(buffer, strlen(t->puerto), t->puerto);
    return buffer;
}

void registrar_stick_destroy(t_registrar_stick* t) {
    free(t->ip);
    free(t->puerto);
    free(t);
}

// ─────────────────────────────────────────────
// LEER STICK
// ─────────────────────────────────────────────
 
t_leer_stick* leer_stick_create(uint32_t dir_fisica, uint32_t tamanio) {
    t_leer_stick* t = malloc(sizeof(t_leer_stick));
    t->dir_fisica = dir_fisica;
    t->tamanio  = tamanio;
    return t;
}
 
t_leer_stick* leer_stick_deserializar(t_buffer* buffer) {
    t_leer_stick* t = malloc(sizeof(t_leer_stick));
    t->dir_fisica = buffer_read_uint32(buffer);
    t->tamanio  = buffer_read_uint32(buffer);
    return t;
}
 
t_buffer* leer_stick_serializar(t_leer_stick* t) {
    uint32_t size = sizeof(uint32_t)*2;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->dir_fisica);
    buffer_add_uint32(buffer, t->tamanio);
    return buffer;
}
 
void leer_stick_destroy(t_leer_stick* t) {
    free(t);
}


// ─────────────────────────────────────────────
// ESCRIBIR STICK
// ─────────────────────────────────────────────

t_escribir_stick* escribir_stick_create(uint32_t dir_fisica, uint32_t tamanio, void* datos) {
    t_escribir_stick* t = malloc(sizeof(t_escribir_stick));
    t->dir_fisica = dir_fisica;
    t->tamanio    = tamanio;
    t->datos      = malloc(tamanio);
    memcpy(t->datos, datos, tamanio);
    return t;
}

t_escribir_stick* escribir_stick_deserializar(t_buffer* buffer) {
    t_escribir_stick* t = malloc(sizeof(t_escribir_stick));
    t->dir_fisica = buffer_read_uint32(buffer);
    t->tamanio    = buffer_read_uint32(buffer);
    t->datos      = malloc(t->tamanio);
    buffer_read(buffer, t->datos, t->tamanio);
    return t;
}

t_buffer* escribir_stick_serializar(t_escribir_stick* t) {
    uint32_t size = sizeof(uint32_t) * 2 + t->tamanio;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->dir_fisica);
    buffer_add_uint32(buffer, t->tamanio);
    buffer_add(buffer, t->datos, t->tamanio);
    return buffer;
}

void escribir_stick_destroy(t_escribir_stick* t) {
    free(t->datos);
    free(t);
}