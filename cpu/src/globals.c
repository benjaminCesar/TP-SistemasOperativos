#include "../include/globals.h"

int variable_global = 0;

t_cpu_config config_cpu;
t_estado_cpu* cpu_estado = NULL;
t_interrupcion* interrupcion_pendiente = NULL;

t_log* logger = NULL;
t_config* config = NULL;
int cpu_id = 0;
int ks_cliente = -1;
int km_cliente = -1;
int ms_cliente = -1; 