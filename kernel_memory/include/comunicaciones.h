#ifndef COMUNICACIONES_H
#define COMUNICACIONES_H

#include "globals.h"
#include "gestion_memoria.h"
#include "memoria_scheduler.h"
#include "memoria_cpu.h"
#include <tads/handshake.h>
#include <tads/paquete.h>
#include <unistd.h>

void* atender_nuevo_cliente(void* fd_cliente_ptr);


#endif