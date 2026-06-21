#ifndef TADS_OPERACIONES_KM_H
#define TADS_OPERACIONES_KM_H

#include <stdint.h>
#include "tads/buffer.h"

// INICIAR_PROCESO
typedef struct {
    uint32_t pid;
    char* path;
} t_iniciar_proceso;

t_iniciar_proceso* iniciar_proceso_create(uint32_t pid, char* path);
t_iniciar_proceso* iniciar_proceso_deserializar(t_buffer* buffer);
t_buffer* iniciar_proceso_serializar(t_iniciar_proceso* t);
void iniciar_proceso_destroy(t_iniciar_proceso* t);

// CREAR_SEGMENTO
typedef struct {
    uint32_t pid;
    uint32_t id_segmento;
    uint32_t tamanio;
} t_crear_segmento;

t_crear_segmento* crear_segmento_create(uint32_t pid, uint32_t id_segmento, uint32_t tamanio);
t_crear_segmento* crear_segmento_deserializar(t_buffer* buffer);
t_buffer* crear_segmento_serializar(t_crear_segmento* t);
void crear_segmento_destroy(t_crear_segmento* t);

// ELIMINAR_SEGMENTO
typedef struct {
    uint32_t pid;
    uint32_t id_segmento;
} t_eliminar_segmento;

t_eliminar_segmento* eliminar_segmento_create(uint32_t pid, uint32_t id_segmento);
t_eliminar_segmento* eliminar_segmento_deserializar(t_buffer* buffer);
t_buffer* eliminar_segmento_serializar(t_eliminar_segmento* t);
void eliminar_segmento_destroy(t_eliminar_segmento* t);

// FINALIZAR_PROCESO
typedef struct {
    uint32_t pid;
} t_finalizar_proceso;

t_finalizar_proceso* finalizar_proceso_create(t_buffer* pid);
t_finalizar_proceso* finalizar_proceso_deserializar(t_buffer* buffer);
t_buffer* finalizar_proceso_serializar(t_finalizar_proceso* t);
void finalizar_proceso_destroy(t_finalizar_proceso* t);

// LEER_MEMORIA / ESCRIBIR_MEMORIA
typedef struct {
    uint32_t pid;
    uint32_t dir_logica;
    uint32_t tamanio;
    void*    datos;      // NULL para lectura, contenido para escritura
} t_operacion_memoria;

t_operacion_memoria* operacion_memoria_lectura_create(uint32_t pid, uint32_t dir_logica, uint32_t tamanio);
t_operacion_memoria* operacion_memoria_escritura_create(uint32_t pid, uint32_t dir_logica, uint32_t tamanio, void* datos);
t_operacion_memoria* operacion_memoria_lectura_deserializar(t_buffer* buffer);
t_operacion_memoria* operacion_memoria_escritura_deserializar(t_buffer* buffer);
t_buffer* operacion_memoria_lectura_serializar(t_operacion_memoria* t);
t_buffer* operacion_memoria_escritura_serializar(t_operacion_memoria* t);
void operacion_memoria_destroy(t_operacion_memoria* t);

typedef struct {
    uint32_t espacio_libre;
} t_respuesta_espacio_libre;

t_respuesta_espacio_libre* respuesta_espacio_libre_create(uint32_t espacio_libre);
t_respuesta_espacio_libre* respuesta_espacio_libre_deserializar(t_buffer* buffer);
t_buffer* respuesta_espacio_libre_serializar(t_respuesta_espacio_libre* t);
void respuesta_espacio_libre_destroy(t_respuesta_espacio_libre* t);

#endif