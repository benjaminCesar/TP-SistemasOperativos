#include "../include/globals.h"

t_swap_config config_swap;

t_log* logger = NULL;
t_config* config = NULL;

int km_cliente = -1;
int swap_file_fd = -1;

uint32_t cantidad_bloques = 0;

volatile sig_atomic_t modulo_activo = 1;