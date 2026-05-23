#include "tads/pid.h"

t_pid* pid_create(uint32_t pid, char* motivo) {
    t_pid* nuevo_pid = malloc(sizeof(t_pid));
    nuevo_pid->pid = pid;
    nuevo_pid->motivo = strdup(motivo);
    return nuevo_pid;
}

void pid_destroy(t_pid* pid) {
    free(pid->motivo);
    free(pid);
}

t_buffer* pid_serializar(t_pid* pid) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, pid->pid);
    buffer_add_string(buffer, strlen(pid->motivo), pid->motivo);
    return buffer;
}

t_pid* pid_deserializar(t_buffer* buffer) {
    uint32_t longitud_motivo;
    uint32_t pid = buffer_read_uint32(buffer);
    char* motivo = buffer_read_string(buffer, &longitud_motivo);
    t_pid* nuevo_pid = pid_create(pid, motivo);
    free(motivo);
    return nuevo_pid;
}