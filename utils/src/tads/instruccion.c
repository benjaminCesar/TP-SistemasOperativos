#include "tads/instruccion.h"

t_instruccion* instruccion_create(uint32_t pid, t_codigo_instruccion codigo, t_list* argumentos) {
    t_instruccion* instruccion = malloc(sizeof(t_instruccion));
    instruccion->pid = pid;
    instruccion->codigo_instruccion = codigo;
    instruccion->argumentos = list_create();
    for (int i = 0; i < list_size(argumentos); i++)
        list_add(instruccion->argumentos, strdup(list_get(argumentos, i)));
        
    if (codigo == MUTEX_CREATE || codigo == MUTEX_LOCK || codigo == MUTEX_UNLOCK || codigo == MEM_ALLOC || codigo == MEM_FREE || codigo == SLEEP || codigo == STDOUT || codigo == STDIN || codigo == INIT_PROC || codigo == EXIT)
        instruccion->es_syscall = true;
    else 
        instruccion->es_syscall = false;

    if (codigo == STDIN || codigo == STDOUT || codigo == MOV_IN || codigo == MOV_OUT || codigo == COPY_MEM)
        instruccion->requiere_traduccion = true;
    else
        instruccion->requiere_traduccion = false;
    return instruccion;
}

void instruccion_destroy(t_instruccion* instruccion) {
    list_destroy_and_destroy_elements(instruccion->argumentos, free);
    free(instruccion);
}

t_buffer* instruccion_serializar(t_instruccion* instruccion) {
    uint32_t n_args = list_size(instruccion->argumentos);

    // Calcular tamaño: codigo + cantidad de args + cada string (uint32 longitud + contenido)
    uint32_t tam = sizeof(uint32_t)  // pid
                 + sizeof(t_codigo_instruccion)  // codigo_instruccion
                 + sizeof(uint32_t); // cantidad de argumentos
    for (uint32_t i = 0; i < n_args; i++) {
        char* arg = list_get(instruccion->argumentos, i);
        tam += sizeof(uint32_t) + strlen(arg) + 1; // longitud + contenido + '\0'
    }

    t_buffer* buffer = buffer_create(tam);
    buffer_add_uint32(buffer, instruccion->pid);
    buffer_add(buffer, &instruccion->codigo_instruccion, sizeof(t_codigo_instruccion));
    buffer_add_uint32(buffer, n_args);
    for (uint32_t i = 0; i < n_args; i++) {
        char* arg = (char*)list_get(instruccion->argumentos, i);
        buffer_add_string(buffer, strlen(arg), arg);
    }

    return buffer;
}

t_instruccion* instruccion_deserializar(t_buffer* buffer) {
    uint32_t pid = buffer_read_uint32(buffer);
    t_codigo_instruccion codigo;
    buffer_read(buffer, &codigo, sizeof(t_codigo_instruccion));
    uint32_t n_args = buffer_read_uint32(buffer);

    t_list* argumentos = list_create();
    for (uint32_t i = 0; i < n_args; i++) {
        uint32_t longitud;
        char* arg = buffer_read_string(buffer, &longitud);
        list_add(argumentos, arg);
    }

    t_instruccion* instruccion = instruccion_create(pid, codigo, argumentos);
    list_destroy_and_destroy_elements(argumentos, free);
    return instruccion;
}