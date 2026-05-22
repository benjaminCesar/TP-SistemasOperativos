#include <tads/interrupcion.h>

t_interrupcion *interrupcion_create(t_codigo_interrupcion codigo, char* motivo) {
    t_interrupcion *interrupcion = malloc(sizeof(t_interrupcion));
    interrupcion->codigo = codigo;
    interrupcion->motivo = strdup(motivo); // Copiamos el string para evitar problemas de memoria
    return interrupcion;
}

void interrupcion_destroy(t_interrupcion *interrupcion) {
    free(interrupcion->motivo); // Liberamos el string
    free(interrupcion);
}

t_buffer *interrupcion_serializar(t_interrupcion *interrupcion) {
    t_buffer *buffer = buffer_create(sizeof(t_codigo_interrupcion) + sizeof(uint32_t) + strlen(interrupcion->motivo) + 1);
    buffer_add(buffer, &interrupcion->codigo, sizeof(t_codigo_interrupcion));
    buffer_add_string(buffer, strlen(interrupcion->motivo), interrupcion->motivo);
    return buffer;
}

t_interrupcion *interrupcion_deserializar(t_buffer *buffer) {
    t_codigo_interrupcion codigo;
    buffer_read(buffer, &codigo, sizeof(t_codigo_interrupcion));
    uint32_t motivo_length;
    char* motivo = buffer_read_string(buffer, &motivo_length);
    t_interrupcion *interrupcion = interrupcion_create(codigo, motivo);
    free(motivo); // Liberamos el string temporal
    return interrupcion;
}
