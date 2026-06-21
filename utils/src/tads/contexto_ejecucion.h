#ifndef TADS_CONTEXTO_EJECUCION_H_
#define TADS_CONTEXTO_EJECUCION_H_

#include <stdlib.h>
#include <stdint.h>
#include <commons/collections/list.h>
#include <tads/buffer.h>

typedef struct {
    uint32_t id;
    uint32_t base;
    uint32_t limite;

    bool suspendido;
    uint32_t* bloques_swap;      // array de números de bloque asignados en SWAP para el segmento
    uint32_t num_bloques_swap;  // longitud del array
} t_segmento;

typedef struct {
    uint32_t pid;

    uint32_t PC;
    
    uint32_t EAX, EBX, ECX, EDX, SI, DI;
    
    uint8_t AX, BX, CX, DX;

    t_list* tabla_segmentos;
} t_contexto_ejecucion;

t_contexto_ejecucion* contexto_ejecucion_create(uint32_t pid);
void                  contexto_ejecucion_destroy(t_contexto_ejecucion* contexto);
void                  contexto_ejecucion_actualizar(t_contexto_ejecucion* destino, t_contexto_ejecucion* origen);
t_buffer*             contexto_ejecucion_serializar(t_contexto_ejecucion* contexto);
t_contexto_ejecucion* contexto_ejecucion_deserializar(t_buffer* buffer);

uint32_t              contexto_leer_registro(t_contexto_ejecucion* ctx, char* str_registro);
void                  contexto_escribir_registro(t_contexto_ejecucion* ctx, char* str_registro, uint32_t valor);
uint32_t              contexto_tamanio_registro(t_contexto_ejecucion* ctx, char* str_registro);

#endif