#include "../include/escuchar_ks.h"

void* escuchar_ks(void* arg) {
    (void) arg;
    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(ks_cliente, &paquete);
        switch (status) {
            case RECV_DESCONEXION:
                log_debug(logger, "KERNEL_SCHEDULER se desconectó. Finalizando escucha.");
                return NULL; // Salimos del hilo de escucha
            case RECV_ERROR:
                log_debug(logger, "Error al recibir paquete de KERNEL_SCHEDULER.");
                continue; // Volvemos a empezar el ciclo de escucha a pesar del error
            default:
                break; // Continuamos con el procesamiento del paquete recibido
        }

        switch (paquete->codigo_operacion) {
            case PID:
                log_debug(logger, "Mensaje recibido de KERNEL_SCHEDULER con codigo de operacion PID");
                t_pid* pid = pid_deserializar(paquete->buffer);

                pthread_mutex_lock(&cpu_estado->mutex);
                // Si no hay proceso carga el PID, sino lo ignora
                if(!cpu_estado->hay_proceso) {
                    cpu_estado->pid_actual = pid->pid;
                    cpu_estado->hay_proceso = true;
                    sem_post(&cpu_estado->sem_recepcion_pid); // Señalizamos que llegó un nuevo PID para que el ciclo de vida del modulo CPU pueda continuar
                }
                pthread_mutex_unlock(&cpu_estado->mutex);
                
                pid_destroy(pid);
                break;

            case INTERRUPCION:
                log_debug(logger, "Mensaje recibido de KERNEL_SCHEDULER con codigo de operacion INTERRUPCION");
                t_interrupcion* interrupcion = interrupcion_deserializar(paquete->buffer);
                
                // Si hay proceso recibe interrupciones, sino las descarta
                pthread_mutex_lock(&cpu_estado->mutex);
                if (cpu_estado->hay_proceso &&
                    interrupcion->pid == cpu_estado->pid_actual) {
                    if (cpu_estado->interrupcion_pendiente == NULL) {
                        // No hay interrupcion pendiente, simplemente la cargamos
                        cpu_estado->hay_interrupcion = true;
                        cpu_estado->interrupcion_pendiente = interrupcion_create(interrupcion->pid, interrupcion->codigo, interrupcion->motivo);

                        log_info(logger, "## Interrupción recibida");
                    } else if (tiene_mayor_prioridad(interrupcion->codigo, cpu_estado->interrupcion_pendiente->codigo)) {
                        // Hay una pendiente pero la nueva es más prioritaria, sobreescribimos
                        log_debug(logger, "Interrupcion recibida mientras se tenía otra. Se sobreescribe por mayor prioridad.");
                        interrupcion_destroy(cpu_estado->interrupcion_pendiente);
                        cpu_estado->interrupcion_pendiente = interrupcion_create(interrupcion->pid, interrupcion->codigo, interrupcion->motivo); // Copiamos la interrupcion para guardarla en el estado de la CPU. Luego la destruimos a la interrupcion deserializada
                        
                        log_info(logger, "## Interrupción recibida");
                    }
                }
                pthread_mutex_unlock(&cpu_estado->mutex);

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

bool tiene_mayor_prioridad(t_codigo_interrupcion codigo_nueva, t_codigo_interrupcion codigo_actual) {

    int prioridad_nueva;
    int prioridad_actual;

    switch (codigo_nueva) {
        case FIN_QUANTUM:
            prioridad_nueva = 3;
            break;
        case DESALOJO_PRIORIDAD:
            prioridad_nueva = 2;
            break;
        case DESALOJO_COMPACTACION:
            prioridad_nueva = 1;
            break;
        default: 
            log_error(logger, "Interrupcion recibida de KERNEL_SCHEDULER con codigo de interrupcion desconocido: %d", codigo_nueva);
            prioridad_nueva = 0;
            break;
    }

    switch (codigo_actual) {
        case FIN_QUANTUM:
            prioridad_actual = 3;
            break;
        case DESALOJO_PRIORIDAD:
            prioridad_actual = 2;
            break;
        case DESALOJO_COMPACTACION:
            prioridad_actual = 1;
            break;
        default: 
            prioridad_actual = 0;
            break;
    }

    return prioridad_nueva < prioridad_actual; // Retorna true si la nueva interrupcion tiene mayor prioridad (numero menor)
}
