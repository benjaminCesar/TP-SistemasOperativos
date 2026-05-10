#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "gestor_memoria.h"

// Códigos de operación para el handshake
typedef enum {
    HANDSHAKE_OK,
    HANDSHAKE_SCHEDULER, 
    HANDSHAKE_CPU,       
    HANDSHAKE_STICK,  
} op_code;

// Funciones declaradas en gestion_memoria que comunicaciones necesita
void registrar_stick(int fd_cliente, uint32_t tamanio);
uint32_t recibir_tamanio(int fd_cliente);

void* atender_nuevo_cliente(void* fd_cliente_ptr);

#endif