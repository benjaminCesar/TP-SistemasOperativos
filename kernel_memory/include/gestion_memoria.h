#ifndef GESTION_MEMORIA_H
#define GESTION_MEMORIA_H

#include "globals.h" 
#include "estructuras_memoria.h"

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%% INICIALIZACION Y FUNCIONES LISTA %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

t_lista* inicializarListaYSemaforo();

void destruirListaYSemaforo(t_lista* listaGenerica);

int tamanio_lista(t_lista* lista);

void agregar_a_lista(t_lista* lista, void* elemento);

void* sacar_de_lista(t_lista* lista, int posicion);


//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%STICKS%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

void registrar_stick(int fd, uint32_t tamanio, const char* ip, const char* puerto);

//int buscar_posicion_stick_por_fd(int fd);

void desconectar_stick(int fd);

t_memory_stick* obtener_stick_por_direccion(uint32_t dir_fisica);

uint32_t obtener_offset_stick(t_memory_stick* stick);

void* leer_de_stick(uint32_t dir_fisica, uint32_t tamanio);

int escribir_en_stick(uint32_t dir_fisica, uint32_t tamanio, void* datos);

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%PROCESO%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

int crear_proceso(uint32_t pid, char* path_instrucciones);

int finalizar_proceso(uint32_t pid);

void destruir_segmento(t_segmento* segmento);

void destruir_proceso(t_proceso* proceso);

t_proceso* buscar_proceso_por_pid(uint32_t pid);

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%CPU%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

int buscar_posicion_cpu_por_fd(int fd);

//char* obtener_instruccion(int pid, int pc);
char* obtener_instruccion(char* path, uint32_t pc);

void notificar_todas_cpus(t_memory_stick* stick, t_codigo_operacion operacion);

void notificacion_alta_stick_a_cpu(t_memory_stick* stick, int fd_cpu); 

void notificacion_baja_stick_a_cpu(t_memory_stick* stick, int fd_cpu); 

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%SWAP%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

void    inicializar_bloques_swap(uint32_t cantidad);

int32_t asignar_bloque_swap(void);

void    liberar_bloque_swap(uint32_t numero);

void*   leer_bloque_de_swap(uint32_t numero_bloque);

int     escribir_bloque_en_swap(uint32_t numero_bloque, void* datos);

int     suspender_proceso(uint32_t pid);

int     dessuspender_proceso(uint32_t pid);

#endif