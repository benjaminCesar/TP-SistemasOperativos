#include "tads/peticion_contexto.h"

t_peticion_contexto* peticion_contexto_create(uint32_t pid) {
    t_peticion_contexto* peticion = malloc(sizeof(t_peticion_contexto));
    peticion->pid = pid;
    return peticion;
}

void peticion_contexto_destroy(t_peticion_contexto* peticion_contexto) {
    free(peticion_contexto);
}

t_buffer* peticion_contexto_serializar(t_peticion_contexto* peticion_contexto) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, peticion_contexto->pid);
    return buffer;
}

t_peticion_contexto* peticion_contexto_deserializar(t_buffer* buffer) {
    uint32_t pid = buffer_read_uint32(buffer);
    return peticion_contexto_create(pid);
}