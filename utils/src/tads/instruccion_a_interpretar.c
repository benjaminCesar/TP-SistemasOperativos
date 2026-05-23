#include "tads/instruccion_a_interpretar.h"

t_instruccion_a_interpretar* instruccion_a_interpretar_create(const char* instruccion) {
    t_instruccion_a_interpretar* instruccion_nueva = malloc(sizeof(t_instruccion_a_interpretar));
    instruccion_nueva->instruccion = strdup(instruccion);
    return instruccion_nueva;
}

void instruccion_a_interpretar_destroy(t_instruccion_a_interpretar* instruccion_nueva) {
    free(instruccion_nueva->instruccion);
    free(instruccion_nueva);
}

t_buffer* instruccion_a_interpretar_serializar(t_instruccion_a_interpretar* instruccion_nueva) {
    uint32_t len = strlen(instruccion_nueva->instruccion);
    t_buffer* buffer = buffer_create(sizeof(uint32_t) + len + 1);
    buffer_add_string(buffer, len, instruccion_nueva->instruccion);
    return buffer;
}

t_instruccion_a_interpretar* instruccion_a_interpretar_deserializar(t_buffer* buffer) {
    uint32_t len;
    char* instruccion_str = buffer_read_string(buffer, &len);

    t_instruccion_a_interpretar* instruccion_nueva = instruccion_a_interpretar_create(instruccion_str);
    free(instruccion_str);

    return instruccion_nueva;
}