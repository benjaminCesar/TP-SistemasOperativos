#ifndef MEMORIA_CPU_H
#define MEMORIA_CPU_H

#include "globals.h"
#include "gestion_memoria.h"
#include <commons/string.h>
#include <conexiones/cliente.h>

void* atender_peticiones_cpu(void* args);

#endif