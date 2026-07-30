#ifndef KS_ATENCION_CPU_H_
#define KS_ATENCION_CPU_H_

#include "globals.h"

void atender_cpu(int fd_cpu);

t_process* crear_proceso_nuevo(uint32_t pid, int32_t ppid, uint32_t prioridad,
                                t_tipo_proc tipo, const char* path);
t_process* crear_proceso_hijo(t_process* padre, uint32_t pid,
                               uint32_t prioridad, const char* path);

void planificarLargoPlazo(void);
void planificarCortoPlazo(void);
void evaluar_desalojo_por_prioridad(void);
bool desalojar_cpus_para_compactacion(void);
void detener_temporizadores_quantum(void);

void finalizar_proceso_scheduler(t_process* proceso, const char* motivo);
const char* nombre_instruccion(t_codigo_instruccion codigo);

#endif
