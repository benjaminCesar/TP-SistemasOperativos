#ifndef KS_MUTEXES_H_
#define KS_MUTEXES_H_

#include "globals.h"

bool mutex_crear(t_process* proceso, const char* nombre);
bool mutex_tomar(t_process* proceso, const char* nombre);
bool mutex_liberar(t_process* proceso, const char* nombre);

/* Elimina al proceso de colas de espera y libera todos los mutex que posea,
 * entregándolos al siguiente bloqueado cuando corresponda. */
void mutex_finalizar_proceso(t_process* proceso);
void recalcular_herencia_prioridades(void);

#endif
