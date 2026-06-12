#include "tads/operaciones_km_ks.h"
 
// ─────────────────────────────────────────────
// INICIAR_PROCESO
// ─────────────────────────────────────────────
 
t_iniciar_proceso* iniciar_proceso_create(uint32_t pid, char* path) {
    t_iniciar_proceso* t = malloc(sizeof(t_iniciar_proceso));
    t->pid  = pid;
    t->path = strdup(path);
    return t;
}
 
t_iniciar_proceso* iniciar_proceso_deserializar(t_buffer* buffer) {
    t_iniciar_proceso* t = malloc(sizeof(t_iniciar_proceso));
    t->pid  = buffer_read_uint32(buffer);
    uint32_t length;
    t->path = buffer_read_string(buffer, &length);
    return t;
}
 
t_buffer* iniciar_proceso_serializar(t_iniciar_proceso* t) {
    uint32_t path_len = strlen(t->path);
    // 4 bytes pid + 4 bytes longitud del string + contenido + '\0'
    uint32_t size = sizeof(uint32_t) + sizeof(uint32_t) + path_len + 1;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->pid);
    buffer_add_string(buffer, path_len, t->path);
    return buffer;
}
 
void iniciar_proceso_destroy(t_iniciar_proceso* t) {
    free(t->path);
    free(t);
}
 
// ─────────────────────────────────────────────
// CREAR_SEGMENTO
// ─────────────────────────────────────────────
 
t_crear_segmento* crear_segmento_create(uint32_t pid, uint32_t id_segmento, uint32_t tamanio) {
    t_crear_segmento* t = malloc(sizeof(t_crear_segmento));
    t->pid         = pid;
    t->id_segmento = id_segmento;
    t->tamanio     = tamanio;
    return t;
}
 
t_crear_segmento* crear_segmento_deserializar(t_buffer* buffer) {
    t_crear_segmento* t = malloc(sizeof(t_crear_segmento));
    t->pid         = buffer_read_uint32(buffer);
    t->id_segmento = buffer_read_uint32(buffer);
    t->tamanio     = buffer_read_uint32(buffer);
    return t;
}
 
t_buffer* crear_segmento_serializar(t_crear_segmento* t) {
    uint32_t size = sizeof(uint32_t) * 3;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->pid);
    buffer_add_uint32(buffer, t->id_segmento);
    buffer_add_uint32(buffer, t->tamanio);
    return buffer;
}
 
void crear_segmento_destroy(t_crear_segmento* t) {
    free(t);
}
 
// ─────────────────────────────────────────────
// ELIMINAR_SEGMENTO
// ─────────────────────────────────────────────

t_eliminar_segmento* eliminar_segmento_create(uint32_t pid, uint32_t id_segmento) {
    t_eliminar_segmento* t = malloc(sizeof(t_eliminar_segmento));
    t->pid         = pid;
    t->id_segmento = id_segmento;
    return t;
}
 
t_eliminar_segmento* eliminar_segmento_deserializar(t_buffer* buffer) {
    t_eliminar_segmento* t = malloc(sizeof(t_eliminar_segmento));
    t->pid         = buffer_read_uint32(buffer);
    t->id_segmento = buffer_read_uint32(buffer);
    return t;
}
 
t_buffer* eliminar_segmento_serializar(t_eliminar_segmento* t) {
    uint32_t size = sizeof(uint32_t) * 2;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->pid);
    buffer_add_uint32(buffer, t->id_segmento);
    return buffer;
}
 
void eliminar_segmento_destroy(t_eliminar_segmento* t) {
    free(t);
}

// ─────────────────────────────────────────────
// FINALIZAR_PROCESO
// ─────────────────────────────────────────────
 
t_finalizar_proceso* finalizar_proceso_create(t_buffer* buffer) {
    t_finalizar_proceso* t = malloc(sizeof(t_finalizar_proceso));
    t->pid = buffer_read_uint32(buffer);
    return t;
}
 
t_finalizar_proceso* finalizar_proceso_deserializar(t_buffer* buffer) {
    t_finalizar_proceso* t = malloc(sizeof(t_finalizar_proceso));
    t->pid = buffer_read_uint32(buffer);
    return t;
}
 
t_buffer* finalizar_proceso_serializar(t_finalizar_proceso* t) {
    uint32_t size = sizeof(uint32_t);
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->pid);
    return buffer;
}
 
void finalizar_proceso_destroy(t_finalizar_proceso* t) {
    free(t);
}
 
// ─────────────────────────────────────────────
// LEER_MEMORIA / ESCRIBIR_MEMORIA (t_operacion_memoria)
// ─────────────────────────────────────────────
 
// Lectura
t_operacion_memoria* operacion_memoria_lectura_create(uint32_t pid, uint32_t dir_logica, uint32_t tamanio) {
    t_operacion_memoria* t = malloc(sizeof(t_operacion_memoria));
    t->pid        = pid;
    t->dir_logica = dir_logica;
    t->tamanio    = tamanio;
    t->datos      = NULL;
    return t;
}

t_operacion_memoria* operacion_memoria_escritura_create(uint32_t pid, uint32_t dir_logica, uint32_t tamanio, void* datos) {
    t_operacion_memoria* t = malloc(sizeof(t_operacion_memoria));
    t->pid        = pid;
    t->dir_logica = dir_logica;
    t->tamanio    = tamanio;
    t->datos      = malloc(tamanio);
    memcpy(t->datos, datos, tamanio);
    return t;
}

t_operacion_memoria* operacion_memoria_lectura_deserializar(t_buffer* buffer) {
    t_operacion_memoria* t = malloc(sizeof(t_operacion_memoria));
    t->pid        = buffer_read_uint32(buffer);
    t->dir_logica = buffer_read_uint32(buffer);
    t->tamanio    = buffer_read_uint32(buffer);
    t->datos      = NULL;
    return t;
}

t_operacion_memoria* operacion_memoria_escritura_deserializar(t_buffer* buffer) {
    t_operacion_memoria* t = malloc(sizeof(t_operacion_memoria));
    t->pid        = buffer_read_uint32(buffer);
    t->dir_logica = buffer_read_uint32(buffer);
    t->tamanio    = buffer_read_uint32(buffer);
    t->datos      = malloc(t->tamanio);
    buffer_read(buffer, t->datos, t->tamanio);
    return t;
}
 
t_buffer* operacion_memoria_lectura_serializar(t_operacion_memoria* t) {
    uint32_t size = sizeof(uint32_t) * 3;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->pid);
    buffer_add_uint32(buffer, t->dir_logica);
    buffer_add_uint32(buffer, t->tamanio);
    return buffer;
}

t_buffer* operacion_memoria_escritura_serializar(t_operacion_memoria* t) {
    uint32_t size = sizeof(uint32_t) * 3 + t->tamanio;
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->pid);
    buffer_add_uint32(buffer, t->dir_logica);
    buffer_add_uint32(buffer, t->tamanio);
    buffer_add(buffer, t->datos, t->tamanio);
    return buffer;
}
 
void operacion_memoria_destroy(t_operacion_memoria* t) {
    if (t->datos != NULL) free(t->datos);
    free(t);
}
 
// ─────────────────────────────────────────────
// RESPUESTA_ESPACIO_LIBRE
// ─────────────────────────────────────────────
 
t_respuesta_espacio_libre* respuesta_espacio_libre_create(uint32_t espacio_libre) {
    t_respuesta_espacio_libre* t = malloc(sizeof(t_respuesta_espacio_libre));
    t->espacio_libre = espacio_libre;
    return t;
}
 
t_respuesta_espacio_libre* respuesta_espacio_libre_deserializar(t_buffer* buffer) {
    t_respuesta_espacio_libre* t = malloc(sizeof(t_respuesta_espacio_libre));
    t->espacio_libre = buffer_read_uint32(buffer);
    return t;
}
 
t_buffer* respuesta_espacio_libre_serializar(t_respuesta_espacio_libre* t) {
    uint32_t size = sizeof(uint32_t);
    t_buffer* buffer = buffer_create(size);
    buffer_add_uint32(buffer, t->espacio_libre);
    return buffer;
}
 
void respuesta_espacio_libre_destroy(t_respuesta_espacio_libre* t) {
    free(t);
}