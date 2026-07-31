#ifndef KS_PLANIFICACION_MEDIANO_H_
#define KS_PLANIFICACION_MEDIANO_H_

#include "globals.h"

/* Un único hilo bloqueado por condición administra tanto los timeouts de
 * suspensión como los intentos de des-suspensión. No hay espera activa. */
bool iniciar_planificador_mediano(void);
void detener_planificador_mediano(void);

/* Debe invocarse cada vez que un proceso entra a BLOCK. */
void registrar_bloqueo_para_suspension(t_process* proceso);

/* Completa un bloqueo de IO o Mutex. Si la suspensión está en curso, deja
 * registrada la transición que deberá efectuarse al terminar. */
t_resultado_desbloqueo desbloquear_proceso(t_process* proceso, bool fue_io);
/* Variante para operaciones atómicas del Scheduler que necesitan mover al
 * proceso a READY sin despacharlo todavía (por ejemplo, transferir un Mutex
 * antes de retornar al dueño que ejecutó MUTEX_UNLOCK). */
t_resultado_desbloqueo desbloquear_proceso_sin_planificar(t_process* proceso,
                                                           bool fue_io);

/* Notifica que pudo haberse liberado o ampliado memoria y que corresponde
 * recorrer SUSP. READY por prioridad y antigüedad. */
void solicitar_planificacion_mediano(void);

#endif
