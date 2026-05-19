#ifndef COMUNICACIONES_H
#define COMUNICACIONES_H

#include "gestor_memoria.h"
#include <tads/handshake.h>
#include <tads/paquete.h>

// Funciones declaradas en gestion_memoria que comunicaciones necesita
void registrar_stick(int fd_cliente, uint32_t tamanio);

void* atender_nuevo_cliente(void* fd_cliente_ptr);

#endif