#ifndef KS_ATENCION_CPU_H_
#define KS_ATENCION_CPU_H_

#include "globals.h"

void atender_cpu(int fd_cpu);
void encolar(t_cola_proc* cola, t_process* proceso);
t_process* crear_proceso_nuevo(int pid, t_proc_prioridad prioridad);
t_process* desencolar(t_cola_proc* cola);

#endif