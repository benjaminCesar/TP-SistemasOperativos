#ifndef KS_ATENCION_CPU_H_
#define KS_ATENCION_CPU_H_

#include "globals.h"

void atender_cpu(int fd_cpu);
t_process* crear_proceso_nuevo(int pid, int prioridad, t_tipo_proc tipo);
t_process* crear_proceso_hijo(t_process* p_padre);
void encolar(t_estado_proceso estado, t_process* proceso);
void desencolar(t_estado_proceso cola, t_process* proceso);
t_process* buscar_proceso(t_estado_proceso cola, int pid);
void planificarLargoPlazo();
void pasar_ready_a_exec_prioridad_alta();

#endif