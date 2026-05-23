#ifndef MEMORIA_H_
#define MEMORIA_H_

#include "globals.h"
#include "inicializar_memoria.h"

// Definiciones de variables globales
t_km_config config_km;
t_log*    logger   = NULL;
t_config* config   = NULL;

t_lista* lista_cpus;
t_lista* lista_sticks;
t_lista* lista_procesos;

int fd_kernel_scheduler = -1;
int fd_swap             = -1;
int fd_escucha          = -1;

int swap_block_size    = 0;
int swap_tam_total     = 0;
uint32_t tamanio_memoria_total = 0;

#endif