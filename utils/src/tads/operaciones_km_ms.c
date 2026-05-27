#include "tads/operaciones_km_ms.h"

// ─────────────────────────────────────────────
// REGISTRAR STICK
// ─────────────────────────────────────────────

t_registrar_stick* registrar_stick_create(uint32_t tamanio) {
    t_registrar_stick* t = malloc(sizeof(t_registrar_stick));
    t->tamanio  = tamanio;
    return t;
}
 
t_registrar_stick* registrar_stick_deserializar(t_buffer* buffer) {
    t_registrar_stick* t = malloc(sizeof(t_registrar_stick));
    t->tamanio  = buffer_read_uint32(buffer);
    return t;
}
 
t_buffer* registrar_stick_serializar(t_registrar_stick* t) {
    uint32_t size = sizeof(uint32_t);
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->tamanio);
    return buffer;
}
 
void registrar_stick_destroy(t_registrar_stick* t) {
    free(t);
}

