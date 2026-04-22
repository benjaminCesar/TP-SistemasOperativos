#ifndef KERNEL_MEMORY_H_
#define KERNEL_MEMORY_H_

#include "gestor_memoria.h"
#include "inicializar_memoria.h"

t_log* memoria_logger;
t_config* kernel_memory_config;

char*       puerto_escucha;
int         segment_max_size;
char*       allocation_strategy;
int         instruction_delay;
int         compaction_delay;
char*       scripts_basepath;
//char*       path_instrucciones;
t_log_level log_level;

int         fd_escucha;
int         fd_kernel_scheduler;
int         fd_cpu;
int         fd_memory_sticks;
int         fd_swap;
t_lista*     lista_cpus;
t_lista*     lista_sticks;

#endif
