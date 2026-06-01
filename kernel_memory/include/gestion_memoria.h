#ifndef GESTION_MEMORIA_H
#define GESTION_MEMORIA_H

#include "globals.h" 

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%% INICIALIZACION Y FUNCIONES LISTA %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

t_lista* inicializarListaYSemaforo();

void destruirListaYSemaforo(t_lista* listaGenerica);

int tamanio_lista(t_lista* lista);

void agregar_a_lista(t_lista* lista, void* elemento);

void* sacar_de_lista(t_lista* lista, int posicion);


//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%STICKS%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

void registrar_stick(int fd, uint32_t tamanio);

int buscar_posicion_stick_por_fd(int fd);

void desconectar_stick(int fd);


//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%PROCESO%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

int crear_proceso(uint32_t pid, char* path_instrucciones);

int finalizar_proceso(uint32_t pid);

t_proceso* buscar_proceso_por_pid(uint32_t pid);

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%CPU%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

int buscar_posicion_cpu_por_fd(int fd);

//char* obtener_instruccion(int pid, int pc);
char* obtener_instruccion(char* path, uint32_t pc);

void notificar_todas_cpus(t_memory_stick* stick, t_codigo_operacion operacion);

void notificacion_alta_stick_a_cpu(t_memory_stick* stick, int fd_cpu); 

void notificacion_baja_stick_a_cpu(t_memory_stick* stick, int fd_cpu); 

#endif