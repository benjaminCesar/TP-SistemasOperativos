#ifndef TADS_INSTRUCCION_H_
#define TADS_INSTRUCCION_H_

#include <stdint.h>
#include <stdbool.h>
#include "commons/collections/list.h"
#include "tads/buffer.h"

typedef enum {
    NOOP,
    SET,
    MOV_IN,
    MOV_OUT,
    SUM,
    SUB,
    JNZ,
    COPY_MEM,
    /* --- SYSCALLS --- */
    MUTEX_CREATE,
    MUTEX_LOCK,
    MUTEX_UNLOCK,
    MEM_ALLOC,
    MEM_FREE,
    SLEEP,
    STDOUT,
    STDIN,
    INIT_PROC,
    EXIT
} t_codigo_instruccion;

typedef struct {
    uint32_t pid;
    t_codigo_instruccion codigo_instruccion;
    t_list* argumentos;
    bool es_syscall;
    bool requiere_traduccion; // indica si la instruccion necesita traduccion de direccion logica a fisica
} t_instruccion;

t_instruccion* instruccion_create(uint32_t pid, t_codigo_instruccion codigo, t_list* argumentos);
void instruccion_destroy(t_instruccion* instruccion);
t_buffer* instruccion_serializar(t_instruccion* instruccion);
t_instruccion* instruccion_deserializar(t_buffer* buffer);

#endif