#ifndef MEMORIA_H_
#define MEMORIA_H_

#include "globals.h"
#include "inicializar_memoria.h"

// Variables Globales
t_km_config config_km;
t_log* logger;
t_config* config;

int variable_global = 0;

t_log* logger = NULL;
t_config* config = NULL;

t_lista* lista_cpus;
t_lista* lista_sticks;
t_lista* lista_procesos;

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
int fd_swap;
int swap_block_size;
int swap_tam_total;

int fd_kernel_scheduler = -1;
int fd_swap             = -1;

uint32_t tamanio_memoria_total;

#endif