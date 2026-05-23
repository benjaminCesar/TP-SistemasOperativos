#include "../include/escuchar_ks.h"

void* escuchar_ks() {
    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(ks_cliente, &paquete);
        switch (status) {
            case RECV_DESCONEXION:
                log_debug(logger, "KERNEL_SCHEDULER se desconectó. Finalizando escucha.");
                return NULL; // Salimos del hilo de escucha
            case RECV_ERROR:
                log_debug(logger, "Error al recibir paquete de KERNEL_SCHEDULER. Finalizando escucha.");
                continue; // Volvemos a empezar el ciclo de escucha a pesar del error
            default:
                break; // Continuamos con el procesamiento del paquete recibido
        }

        switch (paquete->codigo_operacion) {
            case PID:
                log_debug(logger, "Mensaje recibido de KERNEL_SCHEDULER con codigo de operacion PID");
                t_pid* pid = pid_deserializar(paquete->buffer);

                pthread_mutex_lock(&cpu_estado->mutex);
                if(!cpu_estado->hay_proceso) {
                    cpu_estado->pid_actual = pid->pid;
                    cpu_estado->hay_proceso = true;
                }
                pthread_mutex_unlock(&cpu_estado->mutex);

                sem_post(&cpu_estado->sem_recepcion_pid); // Señalizamos que llegó un nuevo PID para que el ciclo de vida del modulo CPU pueda continuar

                pid_destroy(pid);
                break;

            case INTERRUPCION:
                log_debug(logger, "Mensaje recibido de KERNEL_SCHEDULER con codigo de operacion INTERRUPCION");
                t_interrupcion* interrupcion = interrupcion_deserializar(paquete->buffer);
                
                if (cpu_estado->hay_proceso) {
                    pthread_mutex_lock(&cpu_estado->mutex);
                    if (cpu_estado->interrupcion_pendiente != NULL) {
                        log_debug(logger, "Interrupcion recibida de KERNEL_SCHEDULER mientras se estaba atendiendo otra interrupcion. Se sobreescribe la interrupcion pendiente.");
                        interrupcion_destroy(cpu_estado->interrupcion_pendiente);
                    }
                    cpu_estado->hay_interrupcion = true;
                    cpu_estado->interrupcion_pendiente = interrupcion_create(interrupcion->codigo, interrupcion->motivo); // Copiamos la interrupcion para guardarla en el estado de la CPU. Luego la destruimos a la interrupcion deserializada
                    pthread_mutex_unlock(&cpu_estado->mutex);
                }

                interrupcion_destroy(interrupcion);
                break;

            default:
                log_debug(logger, "Mensaje recibido de KERNEL_SCHEDULER con codigo de operacion desconocido: %d", paquete->codigo_operacion);
                break;
        } 

        paquete_destroy(paquete);
    }

    return NULL;
}