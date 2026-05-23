#ifndef MEMORIA_SCHEDULER_H
#define MEMORIA_SCHEDULER_H

#include "globals.h"
#include "gestion_memoria.h"
#include <commons/string.h>
#include <conexiones/cliente.h>

void atender_memoria_scheduler(int fd_kernel);

#endif