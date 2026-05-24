#include "../include/globals.h"

int variable_global = 0;
t_km_config config_km;
t_log* logger = NULL;
t_config* config = NULL;

int fd_kernel_scheduler = -1;
int fd_swap             = -1;
int fd_escucha          = -1;

t_lista* lista_cpus = NULL;
t_lista* lista_sticks = NULL;
t_lista* lista_procesos = NULL;

int swap_block_size = 0;
int swap_tam_total = 0;
uint32_t tamanio_memoria_total = 0;