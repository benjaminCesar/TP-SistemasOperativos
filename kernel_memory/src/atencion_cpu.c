#include "../include/atencion_cpu.h"
#include <unistd.h>

static int enviar_paquete_cpu(int fd, t_paquete* paquete) {
    pthread_mutex_lock(&mutex_envios_cpus);
    int resultado = paquete_send(paquete, fd);
    pthread_mutex_unlock(&mutex_envios_cpus);
    return resultado;
}

static void responder_vacio(int fd, t_codigo_operacion codigo) {
    t_paquete* respuesta = paquete_create(codigo, buffer_create(0));
    enviar_paquete_cpu(fd, respuesta);
    paquete_destroy(respuesta);
}

static void actualizar_registros_desde_cpu(t_contexto_ejecucion* destino,
                                           const t_contexto_ejecucion* origen) {
    destino->PC = origen->PC;
    destino->EAX = origen->EAX;
    destino->EBX = origen->EBX;
    destino->ECX = origen->ECX;
    destino->EDX = origen->EDX;
    destino->SI = origen->SI;
    destino->DI = origen->DI;
    destino->AX = origen->AX;
    destino->BX = origen->BX;
    destino->CX = origen->CX;
    destino->DX = origen->DX;
}

void atender_cpu(int fd_cpu) {
    uint8_t respuesta_handshake = 1;
    if (send(fd_cpu, &respuesta_handshake, sizeof(uint8_t), 0) <= 0) return;

    /* Segundo mensaje: registro explícito de la CPU. */
    t_paquete* registro = paquete_recv(fd_cpu);
    if (registro == NULL) return;

    if (registro->codigo_operacion != REGISTRAR_CPU ||
        registro->buffer->size < sizeof(uint32_t)) {
        log_error(logger, "CPU mandó código inesperado al registrarse: %d",
                  registro->codigo_operacion);
        paquete_destroy(registro);
        return;
    }

    int cpu_id = (int) buffer_read_uint32(registro->buffer);
    paquete_destroy(registro);

    t_cpu* cpu = malloc(sizeof(t_cpu));
    cpu->fd = fd_cpu;
    cpu->id = cpu_id;
    agregar_a_lista(lista_cpus, cpu);

    log_info(logger, "## CPU %d Conectada", cpu_id);

    /* Se mantiene este entero crudo porque la CPU ya tenía ese punto del
     * contrato implementado. Más adelante puede migrarse a un TAD sin cambiar
     * el comportamiento funcional. */
    int tam_max_segmento = config_km.segment_max_size;
    pthread_mutex_lock(&mutex_envios_cpus);
    int enviados_tam = send(fd_cpu, &tam_max_segmento, sizeof(int), 0);
    pthread_mutex_unlock(&mutex_envios_cpus);
    if (enviados_tam <= 0) return;

    /* Una CPU puede conectarse después de los sticks. Se le informa el mapa
     * actual antes de empezar a ejecutar procesos. */
    pthread_mutex_lock(&lista_sticks->mutex);
    for (int i = 0; i < list_size(lista_sticks->lista); i++) {
        t_memory_stick* stick = list_get(lista_sticks->lista, i);
        notificacion_alta_stick_a_cpu(stick, fd_cpu);
    }
    pthread_mutex_unlock(&lista_sticks->mutex);

    while (1) {
        t_paquete* paquete = paquete_recv(fd_cpu);
        if (paquete == NULL) {
            int posicion = buscar_posicion_cpu_por_fd(fd_cpu);
            t_cpu* desconectada = sacar_de_lista(lista_cpus, posicion);
            free(desconectada);
            break;
        }

        switch (paquete->codigo_operacion) {
            case PETICION_INSTRUCCION: {
                t_peticion_instruccion* peticion = peticion_instruccion_deserializar(paquete->buffer);
                uint32_t pid = peticion->pid;
                uint32_t pc = peticion->PC;
                peticion_instruccion_destroy(peticion);

                t_proceso* proceso = buscar_proceso_por_pid(pid);
                if (proceso == NULL) {
                    log_error(logger, "PID %u inexistente al pedir instrucción", pid);
                    responder_vacio(fd_cpu, MEMORIA_ERROR);
                    break;
                }

                char* instruccion = obtener_instruccion(proceso->path_instrucciones, pc);
                if (instruccion == NULL) {
                    log_error(logger, "PID %u - No existe instrucción para PC %u", pid, pc);
                    responder_vacio(fd_cpu, MEMORIA_ERROR);
                    break;
                }

                log_info(logger, "## PID: %u - Obtener instrucción: %u - Instrucción: %s",
                         pid, pc, instruccion);
                usleep(config_km.instrucion_delay * 1000);

                t_instruccion_a_interpretar* payload = instruccion_a_interpretar_create(instruccion);
                t_paquete* respuesta = paquete_create(INSTRUCCION_A_INTERPRETAR,
                                                       instruccion_a_interpretar_serializar(payload));
                enviar_paquete_cpu(fd_cpu, respuesta);
                paquete_destroy(respuesta);
                instruccion_a_interpretar_destroy(payload);
                free(instruccion);
                break;
            }

            case PETICION_CONTEXTO: {
                t_peticion_contexto* peticion = peticion_contexto_deserializar(paquete->buffer);
                uint32_t pid = peticion->pid;
                peticion_contexto_destroy(peticion);

                t_proceso* proceso = buscar_proceso_por_pid(pid);
                if (proceso == NULL) {
                    log_error(logger, "PID %u inexistente al pedir contexto", pid);
                    responder_vacio(fd_cpu, MEMORIA_ERROR);
                    break;
                }

                t_paquete* respuesta = paquete_create(CONTEXTO_EJECUCION,
                                                       contexto_ejecucion_serializar(proceso->contexto_ejecucion));
                enviar_paquete_cpu(fd_cpu, respuesta);
                paquete_destroy(respuesta);
                log_debug(logger, "## PID: %u - Contexto enviado a CPU", pid);
                break;
            }

            case GUARDAR_CONTEXTO: {
                t_contexto_ejecucion* contexto = contexto_ejecucion_deserializar(paquete->buffer);
                uint32_t pid = contexto->pid;
                t_proceso* proceso = buscar_proceso_por_pid(pid);

                if (proceso == NULL) {
                    log_error(logger, "PID %u inexistente al guardar contexto", pid);
                    contexto_ejecucion_destroy(contexto);
                    responder_vacio(fd_cpu, MEMORIA_ERROR);
                    break;
                }

                /* La tabla de segmentos del Kernel Memory es autoritativa: contiene
                 * además el estado de suspensión y los bloques de SWAP, datos que
                 * no viajan a la CPU. La CPU sólo devuelve registros y PC. */
                actualizar_registros_desde_cpu(proceso->contexto_ejecucion, contexto);
                contexto_ejecucion_destroy(contexto);
                log_debug(logger, "## PID: %u - Contexto guardado", pid);

                /* Confirmación necesaria para ordenar CPU->KM antes de
                 * CPU->Scheduler. */
                responder_vacio(fd_cpu, MEMORIA_OK);
                break;
            }

            default:
                log_warning(logger, "Operación desconocida desde CPU (fd: %d, cod_op: %d)",
                            fd_cpu, paquete->codigo_operacion);
                break;
        }

        paquete_destroy(paquete);
    }
}
