#include "tads/peticion_instruccion.h"

t_peticion_instruccion* solicitud_instruccion_create(uint32_t pid, uint32_t PC) {
    t_peticion_instruccion* solicitud = malloc(sizeof(t_peticion_instruccion));
    solicitud->pid = pid;
    solicitud->PC = PC;
    return solicitud;
}

void solicitud_instruccion_destroy(t_peticion_instruccion* solicitud) {
    free(solicitud);
}

t_buffer* solicitud_instruccion_serializar(t_peticion_instruccion* solicitud) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t) * 2);
    buffer_add_uint32(buffer, solicitud->pid);
    buffer_add_uint32(buffer, solicitud->PC);
    return buffer;
}

t_peticion_instruccion* solicitud_instruccion_deserializar(t_buffer* buffer) {
    uint32_t pid = buffer_read_uint32(buffer);
    uint32_t PC = buffer_read_uint32(buffer);
    return solicitud_instruccion_create(pid, PC);
}