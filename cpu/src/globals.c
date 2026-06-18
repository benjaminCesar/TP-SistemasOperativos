#include "../include/globals.h"

t_cpu_config config_cpu;
t_estado_cpu* cpu_estado = NULL;

pthread_mutex_t mutex_memory_sticks;
t_list* memory_sticks = NULL;

t_log* logger = NULL;
t_config* config = NULL;
int cpu_id = 0;
int ks_cliente = -1;
int km_cliente = -1;
int ms_cliente = -1; 
int tam_max_segmento = -1;