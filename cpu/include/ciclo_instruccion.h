#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include "executes_instrucciones.h"

typedef t_resultado_execute* (*EjecutadorInstruccion)(t_instruccion*);

void ciclo_instruccion();
void fetch();
t_instruccion* decode();
t_codigo_instruccion obtener_codigo_instruccion(char* str_codigo_instruccion);
EjecutadorInstruccion execute_factory(t_codigo_instruccion codigo_instruccion);
void enviar_contexto_a_kernel_memory(t_contexto_ejecucion* contexto);
void sobreescribir_argumentos_instruccion(t_instruccion* instruccion, uint32_t direccion_fisica, uint32_t tamanio);
void enviar_syscall_a_kernel_scheduler(t_instruccion* instruccion);
void enviar_proceso_a_kernel_scheduler(uint32_t pid, t_codigo_interrupcion codigo);

// Cuidado que esta funcion tiene mutex internos
bool check_interrupt();

#endif