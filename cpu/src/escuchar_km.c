#include "../include/escuchar_km.h"

void* escuchar_km(void* arg) {
    (void) arg;
    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(km_cliente, &paquete);
        switch (status) {
            case RECV_DESCONEXION:
                log_debug(logger, "KERNEL_MEMORY se desconectó. Finalizando escucha.");
                return NULL; // Salimos del hilo de escucha
            case RECV_ERROR:
                log_debug(logger, "Error al recibir paquete de KERNEL_MEMORY.");
                continue; // Volvemos a empezar el ciclo de escucha a pesar del error
            default:
                break; // Continuamos con el procesamiento del paquete recibido
        }

        switch (paquete->codigo_operacion) {
            // TODO definir casos de mensajes que KERNEL_MEMORY le puede enviar a CPU
            case CONTEXTO_EJECUCION:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion CONTEXTO_EJECUCION");
                t_contexto_ejecucion* contexto = contexto_ejecucion_deserializar(paquete->buffer);
                
                pthread_mutex_lock(&cpu_estado->mutex);
                if (cpu_estado->contexto_pendiente == NULL) 
                    cpu_estado->contexto_pendiente = contexto_ejecucion_create(contexto->pid); // Creamos un nuevo contexto de ejecucion para guardarlo en el estado de la CPU. Luego lo destruimos a este contexto deserializado
                contexto_ejecucion_actualizar(cpu_estado->contexto_pendiente, contexto);
                pthread_mutex_unlock(&cpu_estado->mutex);

                sem_post(&cpu_estado->sem_recepcion_contexto); // Señalizamos que llegó un nuevo contexto de ejecucion para que el ciclo de vida del modulo CPU pueda continuar
                
                contexto_ejecucion_destroy(contexto);
                break;

            case INSTRUCCION_A_INTERPRETAR:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion INSTRUCCION_A_INTERPRETAR");
                t_instruccion_a_interpretar* instruccion = instruccion_a_interpretar_deserializar(paquete->buffer);

                pthread_mutex_lock(&cpu_estado->mutex);
                if (cpu_estado->instruccion_pendiente != NULL) {
                    log_error(logger, "PID: %u - Llegó una nueva instrucción a interpretar mientras había otra pendiente. Se sobreescribe la instrucción pendiente.", cpu_estado->pid_actual);
                    instruccion_a_interpretar_destroy(cpu_estado->instruccion_pendiente);
                }
                cpu_estado->instruccion_pendiente = instruccion_a_interpretar_create(instruccion->instruccion); // Creamos una nueva instruccion a interpretar para guardarla en el estado de la CPU. Luego la destruimos a esta instruccion deserializada
                pthread_mutex_unlock(&cpu_estado->mutex); 
                
                sem_post(&cpu_estado->sem_recepcion_instruccion); // Señalizamos que llegó una nueva instruccion a interpretar para que el ciclo de vida del modulo CPU pueda continuar

                instruccion_a_interpretar_destroy(instruccion);
                break;


            case MEMORIA_OK:
                /* En el contrato CPU-KM, MEMORIA_OK confirma GUARDAR_CONTEXTO. */
                sem_post(&cpu_estado->sem_contexto_guardado);
                break;

            case MEMORY_STICK_ALTA:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion MEMORY_STICK_ALTA");
                t_memory_stick_alta* ms_alta = memory_stick_alta_deserializar(paquete->buffer);

                int ms_cliente_nuevo = conectarse_a_memory_stick(ms_alta->ip, ms_alta->puerto);
                if (ms_cliente_nuevo < 0) {
                    // TODO manejar error de conexion a memory stick
                } else {
                    t_memory_stick_entry* ms_entry = memory_stick_entry_create(ms_cliente_nuevo, ms_alta->base, ms_alta->tamanio);
                    pthread_mutex_lock(&mutex_memory_sticks);
                    list_add_sorted(memory_sticks, ms_entry, _tiene_base_menor_que); // Agregamos el nuevo memory stick a la lista de memory sticks ordenada por dirección base
                    pthread_mutex_unlock(&mutex_memory_sticks);
                }
                
                ms_cliente = 0;
                memory_stick_alta_destroy(ms_alta);
                break;


            case MEMORY_STICK_BAJA: {
                uint32_t id_stick = buffer_read_uint32(paquete->buffer);
                log_warning(logger, "Memory Stick %u desconectado; el Scheduler finalizará por memoria corrupta", id_stick);
                break;
            }

            case MEMORIA_ERROR:
                log_error(logger, "Kernel Memory respondió MEMORIA_ERROR");
                sem_post(&cpu_estado->sem_contexto_guardado);
                break;
            default:
                log_debug(logger, "Mensaje recibido de KERNEL_MEMORY con codigo de operacion desconocido: %d", paquete->codigo_operacion);
                break;
        }

        paquete_destroy(paquete);
    }

    return NULL;
}


int conectarse_a_memory_stick(char* ip, char* puerto) {
    uint8_t respuesta = 0;

    log_debug(logger, "Aguardando que MEMORY_STICK inicie el servidor");
    do {
        ms_cliente = crear_conexion(ip, puerto, logger);
        if (ms_cliente < 0) usleep(200000);
    } while (ms_cliente < 0);

    t_handshake* ms_handshake = handshake_create(CPU);
    t_paquete* ms_handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(ms_handshake));

    int err = paquete_send(ms_handshake_paquete, ms_cliente);
    handshake_destroy(ms_handshake);
    paquete_destroy(ms_handshake_paquete);
    if (err <= 0) {
        log_debug(logger, "Error al enviar handshake a MEMORY_STICK");

        return err;
    }

    err = recv(ms_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);
    if (err <= 0) {
        log_debug(logger, "Error al recibir respuesta del handshake con MEMORY_STICK");

        return err;
    }
    if (!respuesta) {
        log_debug(logger, "MEMORY_STICK rechazo el handshake. Respuesta: %d", respuesta);
        close(ms_cliente);
        return -1;
    }

    t_buffer* registro_buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(registro_buffer, (uint32_t) cpu_id);
    t_paquete* registro = paquete_create(REGISTRAR_CPU, registro_buffer);
    if (paquete_send(registro, ms_cliente) <= 0) {
        paquete_destroy(registro);
        close(ms_cliente);
        return -1;
    }
    paquete_destroy(registro);
    return ms_cliente;
}