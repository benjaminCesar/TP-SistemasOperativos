#include "tads/pid.h"

t_pid* pid_create(uint32_t pid) {
    t_pid* nuevo_pid = malloc(sizeof(t_pid));
    nuevo_pid->pid = pid;
    return nuevo_pid;
}

void pid_destroy(t_pid* pid) {
    free(pid);
}

t_buffer* pid_serializar(t_pid* pid) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, pid->pid);
    return buffer;
}

t_pid* pid_deserializar(t_buffer* buffer) {
    uint32_t pid = buffer_read_uint32(buffer);
    t_pid* nuevo_pid = pid_create(pid);
    return nuevo_pid;
}