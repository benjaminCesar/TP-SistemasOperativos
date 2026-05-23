#ifndef TADS_PID_H_
#define TADS_PID_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include "tads/buffer.h"

typedef struct {
    uint32_t pid;
    char* motivo; // Para cuando la CPU le envia al KERNEL_SCHEDULER un PID con el motivo de su interrupcion
} t_pid;

t_pid* pid_create(uint32_t pid, char* motivo);
void pid_destroy(t_pid* pid);
t_buffer* pid_serializar(t_pid* pid);
t_pid* pid_deserializar(t_buffer* buffer);

#endif