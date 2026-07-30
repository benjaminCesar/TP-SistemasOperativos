#ifndef CPU_ESCUCHAR_KS_H_
#define CPU_ESCUCHAR_KS_H_

#include "globals.h"

void* escuchar_ks(void* arg);

bool tiene_mayor_prioridad(t_codigo_interrupcion codigo_nueva, t_codigo_interrupcion codigo_actual);

#endif