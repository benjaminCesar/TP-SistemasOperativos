#ifndef GESTION_MEMORIA_H
#define GESTION_MEMORIA_H

#include "globals.h" 
#include "comunicaciones.h"

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%% INICIALIZACION Y FUNCIONES LISTA %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

t_lista* inicializarListaYSemaforo();

void destruirListaYSemaforo(t_lista* listaGenerica);

int tamanio_lista(t_lista* lista);

void agregar_a_lista(t_lista* lista, void* elemento);


//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%STICKS%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

void registrar_stick(int fd, uint32_t tamanio);

int buscar_posicion_stick_por_fd(int fd);

void desconectar_stick(int fd);


//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%PROCESO%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

int crear_proceso(uint32_t pid, char* path_instrucciones);

int finalizar_proceso(uint32_t pid);


//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%CPU%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

//char* obtener_instruccion(int pid, int pc);
char* obtener_instruccion(char* path, uint32_t pc);

t_proceso* buscar_proceso_por_pid(uint32_t pid);


#endif