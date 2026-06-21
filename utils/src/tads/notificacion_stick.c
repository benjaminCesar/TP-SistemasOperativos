#include "tads/notificacion_stick.h"

// ─────────────────────────────────────────────
// NOTIFICACION STICK
// ─────────────────────────────────────────────

t_notificacion_stick* notificacion_stick_create(uint32_t id, uint32_t tamanio) {
    t_notificacion_stick* t = malloc(sizeof(t_notificacion_stick));
    t->id = id;
    t->tamanio  = tamanio;
    return t;
}
 
t_notificacion_stick* notificacion_stick_deserializar(t_buffer* buffer) {
    t_notificacion_stick* t = malloc(sizeof(t_notificacion_stick));
    t->id = buffer_read_uint32(buffer);
    t->tamanio  = buffer_read_uint32(buffer);
    return t;
}
 
t_buffer* notificacion_stick_serializar(t_notificacion_stick* t) {
    uint32_t size = sizeof(uint32_t) * 2;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->id);
    buffer_add_uint32(buffer, t->tamanio);
    return buffer;
}
 
void notificacion_stick_destroy(t_notificacion_stick* t) {
    free(t);
}