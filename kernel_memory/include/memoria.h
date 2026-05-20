#ifndef MEMORIA_H_
#define MEMORIA_H_

#include "globals.h"
#include "inicializar_memoria.h"

// Variables Globales
t_km_config config_km;
t_log* logger;
t_config* config;

t_lista* lista_cpus;
t_lista* lista_sticks;

char* log_level;
int   segment_max_size;
char* allocation_strategy;
int   instrucion_delay;
int   compaction_delay;
char* scripts_basepath;

char* puerto_escucha;

int fd_cliente;
int fd_cpu;
int fd_escucha;
int fd_memory_sticks;
int fd_kernel_scheduler;

uint32_t tamanio_memoria_total;

#endif