#include "operaciones_km_ks.h"

// INICIAR_PROCESO
t_iniciar_proceso* iniciar_proceso_deserializar(t_buffer* buffer) {
    t_iniciar_proceso* t = malloc(sizeof(t_iniciar_proceso));
    buffer_read(buffer, &t->pid, sizeof(uint32_t));
    uint32_t len;
    t->path = buffer_read_string(buffer, &len);
    return t;
}
void iniciar_proceso_destroy(t_iniciar_proceso* t) {
    free(t->path);
    free(t);
}

// CREAR_SEGMENTO
t_crear_segmento* crear_segmento_deserializar(t_buffer* buffer) {
    t_crear_segmento* t = malloc(sizeof(t_crear_segmento));
    t->pid         = buffer_read_uint32(buffer);
    t->id_segmento = buffer_read_uint32(buffer);
    t->tamanio     = buffer_read_uint32(buffer);
    return t;
}
t_buffer* crear_segmento_serializar(t_crear_segmento* t) {
    t_buffer* buf = buffer_create(sizeof(uint32_t) * 3);
    buffer_add_uint32(buf, t->pid);
    buffer_add_uint32(buf, t->id_segmento);
    buffer_add_uint32(buf, t->tamanio);
    return buf;
}
void crear_segmento_destroy(t_crear_segmento* t) { free(t); }

// FINALIZAR_PROCESO
t_finalizar_proceso* finalizar_proceso_deserializar(t_buffer* buffer) {
    t_finalizar_proceso* t = malloc(sizeof(t_finalizar_proceso));
    t->pid = buffer_read_uint32(buffer);
    return t;
}
void finalizar_proceso_destroy(t_finalizar_proceso* t) { free(t); }

// LEER_MEMORIA / ESCRIBIR_MEMORIA
t_operacion_memoria* operacion_memoria_deserializar(t_buffer* buffer) {
    t_operacion_memoria* t = malloc(sizeof(t_operacion_memoria));
    t->pid       = buffer_read_uint32(buffer);
    t->dir_logica = buffer_read_uint32(buffer);
    t->tamanio   = buffer_read_uint32(buffer);
    return t;
}
t_buffer* operacion_memoria_serializar(t_operacion_memoria* t) {
    t_buffer* buf = buffer_create(sizeof(uint32_t) * 3);
    buffer_add_uint32(buf, t->pid);
    buffer_add_uint32(buf, t->dir_logica);
    buffer_add_uint32(buf, t->tamanio);
    return buf;
}

void operacion_memoria_destroy(t_operacion_memoria* t) { free(t); }

t_buffer* respuesta_espacio_libre_serializar(t_respuesta_espacio_libre* t) {
    t_buffer* buf = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buf, t->espacio_libre);
    return buf;
}
void respuesta_espacio_libre_destroy(t_respuesta_espacio_libre* t) { free(t); }