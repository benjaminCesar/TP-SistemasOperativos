#include <tads/memory_stick_alta.h>

t_memory_stick_alta *memory_stick_alta_create(uint32_t base, uint32_t tamanio, char* puerto, char* ip) {
    t_memory_stick_alta *memory_stick_alta = malloc(sizeof(t_memory_stick_alta));
    memory_stick_alta->base = base;
    memory_stick_alta->tamanio = tamanio;
    memory_stick_alta->puerto = strdup(puerto);
    memory_stick_alta->ip = strdup(ip);
    return memory_stick_alta;
}

void memory_stick_alta_destroy(t_memory_stick_alta *memory_stick_alta) {
    free(memory_stick_alta->puerto);
    free(memory_stick_alta->ip);
    free(memory_stick_alta);
}

t_buffer *memory_stick_alta_serializar(t_memory_stick_alta *memory_stick_alta) {
    t_buffer *buffer = buffer_create(sizeof(uint32_t) * 2 + sizeof(uint32_t) * 2 + strlen(memory_stick_alta->puerto) + 1 + strlen(memory_stick_alta->ip) + 1);
    buffer_add_uint32(buffer, memory_stick_alta->base);
    buffer_add_uint32(buffer, memory_stick_alta->tamanio);
    buffer_add_string(buffer, strlen(memory_stick_alta->puerto), memory_stick_alta->puerto);
    buffer_add_string(buffer, strlen(memory_stick_alta->ip), memory_stick_alta->ip);
    return buffer;
}

t_memory_stick_alta *memory_stick_alta_deserializar(t_buffer *buffer) {
    uint32_t base = buffer_read_uint32(buffer);
    uint32_t tamanio = buffer_read_uint32(buffer);
    uint32_t puerto_length;
    char* puerto = buffer_read_string(buffer, &puerto_length);
    uint32_t ip_length;
    char* ip = buffer_read_string(buffer, &ip_length);
    t_memory_stick_alta *memory_stick_alta = memory_stick_alta_create(base, tamanio, puerto, ip);
    free(puerto);
    free(ip);
    return memory_stick_alta;
}