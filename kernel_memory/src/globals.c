#include "../include/globals.h"

int variable_global = 0;
t_km_config config_km;
t_log* logger = NULL;
t_config* config = NULL;

int fd_kernel_scheduler = -1;
int fd_swap             = -1;
int fd_escucha          = -1;
pthread_mutex_t mutex_fd_kernel_scheduler = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_envios_cpus = PTHREAD_MUTEX_INITIALIZER;

t_lista* lista_cpus = NULL;
t_lista* lista_procesos = NULL;
t_lista* lista_sticks = NULL;

pthread_mutex_t mutex_fd_swap;
uint32_t swap_block_size = 0;
uint32_t swap_tam_total = 0;
uint32_t swap_cant_bloques = 0;
bool* swap_bloques_libres = NULL;
pthread_mutex_t mutex_swap_bloques;

uint32_t tamanio_memoria_total = 0;