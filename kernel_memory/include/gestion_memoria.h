#ifndef GESTION_MEMORIA_H
#define GESTION_MEMORIA_H

#include "globals.h" 
#include "comunicaciones.h"

t_lista* inicializarListaYSemaforo();

void destruirListaYSemaforo(t_lista* listaGenerica);

int tamanio_lista(t_lista* lista);

void agregar_a_lista(t_lista* lista, void* elemento);

void registrar_stick(int fd, uint32_t tamanio);

int buscar_posicion_stick_por_fd(int fd);

void desconectar_stick(int fd);


#endif