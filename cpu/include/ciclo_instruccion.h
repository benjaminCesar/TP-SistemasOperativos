#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include "executes_instrucciones.h"

typedef void (*EjecutadorInstruccion)(t_instruccion*);

void ciclo_instruccion();
void fetch();
t_instruccion* decode();
t_codigo_instruccion obtener_codigo_instruccion(char* str_codigo_instruccion);
EjecutadorInstruccion execute_factory(t_codigo_instruccion codigo_instruccion);
void check_interrupt();

#endif