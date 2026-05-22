#include "../include/escuchar_km.h"

void* escuchar_km() {
    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(km_cliente, &paquete);
        switch (status) {
            case RECV_DESCONEXION:
                log_debug(logger, "KERNEL_MEMORY se desconectó. Finalizando escucha.");
                return NULL; // Salimos del hilo de escucha
            case RECV_ERROR:
                log_debug(logger, "Error al recibir paquete de KERNEL_MEMORY. Finalizando escucha.");
                continue; // Continuamos escuchando a pesar del error
            default:
                break; // Continuamos con el procesamiento del paquete recibido
        }

        switch (paquete->codigo_operacion) {
            // TODO definir casos de mensajes que KERNEL_MEMORY le puede enviar a CPU
            case CONTEXTO_EJECUCION:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion CONTEXTO_EJECUCION");
                t_contexto_ejecucion* contexto = contexto_ejecucion_deserializar(paquete->buffer);
                
                pthread_mutex_lock(&cpu_estado->mutex);
                ccontexto_ejecucion_actualizar(cpu_estado->contexto_pendiente, contexto);
                pthread_mutex_unlock(&cpu_estado->mutex);

                sem_post(&cpu_estado->sem_recepcion_contexto); // Señalizamos que llegó un nuevo contexto de ejecucion para que el ciclo de vida del modulo CPU pueda continuar
                
                contexto_ejecucion_destroy(contexto);
                break;
            case INSTRUCCION_A_INTERPRETAR:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion INSTRUCCION_A_INTERPRETAR");
                
                // TODO deserializar la instruccion y guardarla en la estructura de datos del modulo CPU correspondiente para que luego el ciclo de vida del modulo CPU pueda ejecutarla
                break;
            /*
            case MEMORY_STICK_ALTA:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion MEMORY_STICK_ALTA");
                // TODO deserializar la informacion del memory stick y guardarla en la estructura de datos del modulo CPU correspondiente
                break;
            case MEMORY_STICK_BAJA:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion MEMORY_STICK_BAJA");
                // TODO deserializar la informacion del memory stick y eliminarlo de la estructura de datos del modulo CPU correspondiente
                break;
            */
            default:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion desconocido: %d", paquete->codigo_operacion);
                break;
        }

        paquete_destroy(paquete);
    }

    return NULL;
}