#include "../include/globals.h"

int variable_global = 0;
t_ms_config config_ms;
t_log* logger = NULL;
t_config* config = NULL;

int km_cliente = 0;
int fd_escucha = 0;

uint32_t ms_tamanio = 0;
pthread_mutex_t mutex_memoria;
char* memoria  = NULL;