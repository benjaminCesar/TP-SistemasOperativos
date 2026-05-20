#ifndef COMUNICACIONES_H
#define COMUNICACIONES_H

#include "globals.h"
#include <tads/handshake.h>
#include <tads/paquete.h>
#include <unistd.h>

// Funciones declaradas en gestion_memoria que comunicaciones necesita
void registrar_stick(int fd_cliente, uint32_t tamanio);

void* atender_nuevo_cliente(void* fd_cliente_ptr);

#endif