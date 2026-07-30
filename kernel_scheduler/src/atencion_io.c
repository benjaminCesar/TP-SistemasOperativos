#include "../include/atencion_io.h"
#include "../include/atencion_cpu.h"
#include "../include/comunicacion_km.h"
#include "../include/planificacion_mediano.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char* tipo_io_a_string(t_tipo_interfaz_io tipo);
static bool tipo_io_valido(t_tipo_interfaz_io tipo);
static t_io_ks* registrar_io(int fd_io);
static void desconectar_io(t_io_ks* interfaz, int fd_atendido);
static bool despachar_io_pendiente(t_process* proceso);
static bool enviar_a_io(t_io_ks* interfaz, t_paquete* paquete);
static void completar_io(uint32_t pid);
static void procesar_respuesta_stdin(t_io_stdin_response* entrada);
static void limpiar_io_pendiente(t_process* proceso);

static const char* tipo_io_a_string(t_tipo_interfaz_io tipo) {
    switch (tipo) {
        case IO_TIPO_STDIN:  return "STDIN";
        case IO_TIPO_STDOUT: return "STDOUT";
        case IO_TIPO_SLEEP:  return "SLEEP";
        default:             return "DESCONOCIDA";
    }
}

static bool tipo_io_valido(t_tipo_interfaz_io tipo) {
    return tipo == IO_TIPO_STDIN || tipo == IO_TIPO_STDOUT || tipo == IO_TIPO_SLEEP;
}

void atender_io(int fd_io) {
    uint8_t respuesta = 1;
    if (send(fd_io, &respuesta, sizeof(uint8_t), 0) <= 0) return;

    t_io_ks* interfaz = registrar_io(fd_io);
    if (interfaz == NULL) return;

    despachar_ios_pendientes(interfaz->tipo);

    while (scheduler_activo) {
        t_paquete* paquete = paquete_recv(fd_io);
        if (paquete == NULL) break;

        pthread_mutex_lock(&mutex_planificacion);
        bool conexion_vigente = interfaz->conectado && interfaz->fd == fd_io;
        pthread_mutex_unlock(&mutex_planificacion);
        if (!conexion_vigente) {
            paquete_destroy(paquete);
            break;
        }

        switch (paquete->codigo_operacion) {
            case IO_FIN_RESPONSE: {
                t_io_fin* fin = io_fin_deserializar(paquete->buffer);
                completar_io(fin->pid);
                io_fin_destroy(fin);
                break;
            }

            case IO_STDIN_RESPONSE: {
                t_io_stdin_response* entrada = io_stdin_response_deserializar(paquete->buffer);
                procesar_respuesta_stdin(entrada);
                io_stdin_response_destroy(entrada);
                break;
            }

            default:
                log_warning(logger, "Interfaz %s envió una operación desconocida: %d",
                            tipo_io_a_string(interfaz->tipo), paquete->codigo_operacion);
                break;
        }

        paquete_destroy(paquete);
    }

    desconectar_io(interfaz, fd_io);
}

static t_io_ks* registrar_io(int fd_io) {
    t_paquete* registro = paquete_recv(fd_io);
    if (registro == NULL) return NULL;

    if (registro->codigo_operacion != REGISTRAR_IO ||
        registro->buffer->size < sizeof(uint32_t)) {
        log_error(logger, "La interfaz IO conectada no envió REGISTRAR_IO");
        paquete_destroy(registro);
        return NULL;
    }

    t_io_registro* datos = io_registro_deserializar(registro->buffer);
    paquete_destroy(registro);

    if (!tipo_io_valido(datos->tipo)) {
        log_error(logger, "La interfaz IO informó un tipo inválido: %d", datos->tipo);
        io_registro_destroy(datos);
        return NULL;
    }

    pthread_mutex_lock(&mutex_planificacion);

    t_io_ks* interfaz = NULL;
    for (int i = 0; i < list_size(lista_ios_ks); i++) {
        t_io_ks* candidata = list_get(lista_ios_ks, i);
        if (candidata->tipo == datos->tipo) {
            interfaz = candidata;
            break;
        }
    }

    if (interfaz == NULL) {
        interfaz = calloc(1, sizeof(t_io_ks));
        interfaz->tipo = datos->tipo;
        pthread_mutex_init(&interfaz->mutex_envio, NULL);
        list_add(lista_ios_ks, interfaz);
    }

    /* No se cambia el fd mientras haya un paquete en vuelo hacia la
     * interfaz anterior. */
    pthread_mutex_lock(&interfaz->mutex_envio);
    int fd_anterior = interfaz->conectado ? interfaz->fd : -1;

    /* Al reemplazar una interfaz del mismo tipo, el hilo viejo ya no puede
     * ejecutar desconectar_io porque su fd deja de ser el vigente. Volvemos
     * despachables sus operaciones antes de publicar la nueva conexión. */
    if (interfaz->conectado && fd_anterior != fd_io) {
        for (int estado = BLOCK; estado <= BLOCK_SUSP; estado++) {
            t_list* bloqueados = dictionary_get(
                dic_planif_procesos, estado_a_string((t_estado_proceso) estado));
            for (int i = 0; bloqueados != NULL && i < list_size(bloqueados); i++) {
                t_process* proceso = list_get(bloqueados, i);
                if (proceso->io_pendiente && proceso->io_tipo == interfaz->tipo &&
                    !proceso->stdin_escritura_pendiente)
                    proceso->io_enviada = false;
            }
        }
    }

    interfaz->fd = fd_io;
    interfaz->conectado = true;

    pthread_mutex_unlock(&interfaz->mutex_envio);
    pthread_mutex_unlock(&mutex_planificacion);

    if (fd_anterior >= 0 && fd_anterior != fd_io) shutdown(fd_anterior, SHUT_RDWR);

    log_info(logger, "## Interfaz IO %s Conectada", tipo_io_a_string(interfaz->tipo));
    io_registro_destroy(datos);
    return interfaz;
}

static void desconectar_io(t_io_ks* interfaz, int fd_atendido) {
    if (interfaz == NULL) return;

    pthread_mutex_lock(&mutex_planificacion);
    if (!interfaz->conectado || interfaz->fd != fd_atendido) {
        pthread_mutex_unlock(&mutex_planificacion);
        return;
    }

    interfaz->conectado = false;
    interfaz->fd = -1;

    /* Los pedidos enviados que no alcanzaron a responder se vuelven
     * despachables cuando la interfaz se reconecte. */
    for (int estado = BLOCK; estado <= BLOCK_SUSP; estado++) {
        t_list* bloqueados = dictionary_get(dic_planif_procesos,
                                            estado_a_string((t_estado_proceso) estado));
        for (int i = 0; bloqueados != NULL && i < list_size(bloqueados); i++) {
            t_process* proceso = list_get(bloqueados, i);
            if (proceso->io_pendiente && proceso->io_tipo == interfaz->tipo &&
                !proceso->stdin_escritura_pendiente)
                proceso->io_enviada = false;
        }
    }

    pthread_mutex_unlock(&mutex_planificacion);

    log_warning(logger, "Interfaz IO %s desconectada",
                tipo_io_a_string(interfaz->tipo));
}

bool solicitar_io(t_process* proceso, t_tipo_interfaz_io tipo,
                  uint32_t direccion_logica, uint32_t tamanio_o_tiempo) {
    if (proceso == NULL || !tipo_io_valido(tipo)) return false;

    pthread_mutex_lock(&mutex_planificacion);

    if (proceso->estado != EXEC) {
        pthread_mutex_unlock(&mutex_planificacion);
        return false;
    }

    t_list* ejecutando = dictionary_get(dic_planif_procesos, estado_a_string(EXEC));
    int posicion = -1;
    for (int i = 0; i < list_size(ejecutando); i++) {
        if (list_get(ejecutando, i) == proceso) {
            posicion = i;
            break;
        }
    }

    if (posicion < 0) {
        pthread_mutex_unlock(&mutex_planificacion);
        return false;
    }

    list_remove(ejecutando, posicion);
    proceso->estado = BLOCK;
    proceso->cpu_id = -1;
    proceso->io_pendiente = true;
    proceso->io_enviada = false;
    proceso->motivo_bloqueo = BLOQUEO_IO;
    proceso->io_tipo = tipo;
    proceso->io_direccion_logica = direccion_logica;
    proceso->io_tamanio = tamanio_o_tiempo;
    proceso->io_operacion_memoria_en_curso = tipo == IO_TIPO_STDOUT;
    proceso->index = list_add(
        dictionary_get(dic_planif_procesos, estado_a_string(BLOCK)), proceso);

    pthread_mutex_unlock(&mutex_planificacion);

    log_info(logger, "## (%u) Pasa del estado EXEC al estado BLOCK", proceso->pid);
    registrar_bloqueo_para_suspension(proceso);

    /* STDOUT necesita leer la memoria antes de enviar el pedido. Se hace en
     * este punto, y no al aparecer la interfaz, para que una desconexión o
     * una suspensión posterior no obligue a leer segmentos alojados en
     * SWAP. Los bytes quedan cacheados hasta recibir IO_FIN_RESPONSE. */
    if (tipo == IO_TIPO_STDOUT) {
        void* datos = NULL;
        t_codigo_operacion resultado = memoria_leer(
            proceso->pid, direccion_logica, tamanio_o_tiempo, &datos);

        pthread_mutex_lock(&mutex_planificacion);
        proceso->io_operacion_memoria_en_curso = false;
        bool vigente = !proceso->finalizando && proceso->estado != PROC_EXIT &&
                       proceso->io_pendiente && proceso->io_tipo == IO_TIPO_STDOUT;
        if (resultado == MEMORIA_OK && vigente) {
            free(proceso->stdout_datos_pendientes);
            proceso->stdout_datos_pendientes = datos;
            proceso->stdout_cantidad_pendiente = tamanio_o_tiempo;
            datos = NULL;
        }
        pthread_cond_broadcast(&cond_estado_mediano);
        pthread_mutex_unlock(&mutex_planificacion);
        free(datos);

        if (resultado != MEMORIA_OK || !vigente) {
            if (vigente) {
                if (resultado == SEGMENTATION_FAULT)
                    finalizar_proceso_scheduler(
                        proceso, "Error: Segmentation Fault (SEG_FAULT)");
                else
                    finalizar_proceso_scheduler(
                        proceso, "Error al leer memoria para STDOUT");
            }
            return false;
        }
    }

    if (!despachar_io_pendiente(proceso)) {
        log_debug(logger, "PID %u espera la conexión de la interfaz %s",
                  proceso->pid, tipo_io_a_string(tipo));
    }

    return true;
}

void despachar_ios_pendientes(t_tipo_interfaz_io tipo) {
    t_list* pendientes = list_create();

    pthread_mutex_lock(&mutex_planificacion);
    for (int estado = BLOCK; estado <= BLOCK_SUSP; estado++) {
        t_list* bloqueados = dictionary_get(dic_planif_procesos,
                                            estado_a_string((t_estado_proceso) estado));
        for (int i = 0; bloqueados != NULL && i < list_size(bloqueados); i++) {
            t_process* proceso = list_get(bloqueados, i);
            if (proceso->io_pendiente && !proceso->io_enviada &&
                proceso->io_tipo == tipo) {
                list_add(pendientes, proceso);
            }
        }
    }
    pthread_mutex_unlock(&mutex_planificacion);

    for (int i = 0; i < list_size(pendientes); i++)
        despachar_io_pendiente(list_get(pendientes, i));

    list_destroy(pendientes);
}

static bool despachar_io_pendiente(t_process* proceso) {
    t_io_ks* interfaz = NULL;
    t_tipo_interfaz_io tipo;
    uint32_t pid;
    uint32_t tamanio;

    pthread_mutex_lock(&mutex_planificacion);

    if (proceso == NULL || !proceso->io_pendiente || proceso->io_enviada ||
        proceso->stdin_escritura_pendiente ||
        (proceso->estado != BLOCK && proceso->estado != BLOCK_SUSP)) {
        pthread_mutex_unlock(&mutex_planificacion);
        return false;
    }

    for (int i = 0; i < list_size(lista_ios_ks); i++) {
        t_io_ks* candidata = list_get(lista_ios_ks, i);
        if (candidata->tipo == proceso->io_tipo && candidata->conectado) {
            interfaz = candidata;
            break;
        }
    }

    if (interfaz == NULL) {
        pthread_mutex_unlock(&mutex_planificacion);
        return false;
    }

    proceso->io_enviada = true;
    tipo = proceso->io_tipo;
    pid = proceso->pid;
    tamanio = proceso->io_tamanio;

    void* datos = NULL;
    if (tipo == IO_TIPO_STDOUT) {
        if (proceso->stdout_cantidad_pendiente != tamanio ||
            (tamanio > 0 && proceso->stdout_datos_pendientes == NULL)) {
            proceso->io_enviada = false;
            pthread_mutex_unlock(&mutex_planificacion);
            log_error(logger,
                      "PID %u no tiene cacheados los %u bytes requeridos para STDOUT",
                      proceso->pid, tamanio);
            return false;
        }
        if (tamanio > 0) {
            datos = malloc(tamanio);
            memcpy(datos, proceso->stdout_datos_pendientes, tamanio);
        }
    }

    pthread_mutex_unlock(&mutex_planificacion);

    t_paquete* paquete = NULL;

    switch (tipo) {
        case IO_TIPO_SLEEP: {
            t_io_sleep* pedido = io_sleep_create(pid, tamanio);
            paquete = paquete_create(IO_SLEEP_REQUEST, io_sleep_serializar(pedido));
            io_sleep_destroy(pedido);
            break;
        }

        case IO_TIPO_STDIN: {
            t_io_stdin_request* pedido = io_stdin_request_create(pid, tamanio);
            paquete = paquete_create(IO_STDIN_REQUEST,
                                     io_stdin_request_serializar(pedido));
            io_stdin_request_destroy(pedido);
            break;
        }

        case IO_TIPO_STDOUT: {
            t_io_stdout_request* pedido = io_stdout_request_create(
                pid, tamanio, datos == NULL ? "" : datos);
            paquete = paquete_create(IO_STDOUT_REQUEST,
                                     io_stdout_request_serializar(pedido));
            io_stdout_request_destroy(pedido);
            free(datos);
            datos = NULL;
            break;
        }

        default:
            break;
    }

    if (paquete == NULL) {
        free(datos);
        return false;
    }

    bool enviado = enviar_a_io(interfaz, paquete);
    paquete_destroy(paquete);

    if (!enviado) {
        pthread_mutex_lock(&mutex_planificacion);
        if (proceso->io_pendiente) proceso->io_enviada = false;
        if (interfaz->fd >= 0) shutdown(interfaz->fd, SHUT_RDWR);
        pthread_mutex_unlock(&mutex_planificacion);
        return false;
    }

    return true;
}

static bool enviar_a_io(t_io_ks* interfaz, t_paquete* paquete) {
    pthread_mutex_lock(&interfaz->mutex_envio);
    int enviados = paquete_send(paquete, interfaz->fd);
    pthread_mutex_unlock(&interfaz->mutex_envio);
    return enviados > 0;
}

static void procesar_respuesta_stdin(t_io_stdin_response* entrada) {
    t_process* proceso = obtener_por_pid(BLOCK, entrada->pid);
    if (proceso == NULL) proceso = obtener_por_pid(BLOCK_SUSP, entrada->pid);

    if (proceso == NULL || !proceso->io_pendiente ||
        proceso->io_tipo != IO_TIPO_STDIN) {
        log_warning(logger, "Respuesta STDIN para PID %u sin una operación pendiente",
                    entrada->pid);
        return;
    }

    if (entrada->cantidad != proceso->io_tamanio) {
        log_error(logger,
                  "STDIN devolvió %u bytes para PID %u, pero se esperaban %u",
                  entrada->cantidad, entrada->pid, proceso->io_tamanio);
        finalizar_proceso_scheduler(proceso, "Error de tamaño en STDIN");
        return;
    }

    bool guardar_hasta_dessuspender = false;

    pthread_mutex_lock(&mutex_planificacion);
    while (scheduler_activo && proceso->suspension_en_curso && !proceso->finalizando)
        pthread_cond_wait(&cond_estado_mediano, &mutex_planificacion);

    if (proceso->finalizando || proceso->estado == PROC_EXIT) {
        pthread_mutex_unlock(&mutex_planificacion);
        return;
    }

    guardar_hasta_dessuspender = proceso->memoria_suspendida ||
                                 proceso->estado == BLOCK_SUSP ||
                                 proceso->estado == READY_SUSP;

    if (guardar_hasta_dessuspender) {
        free(proceso->stdin_datos_pendientes);
        proceso->stdin_datos_pendientes = malloc(entrada->cantidad);
        memcpy(proceso->stdin_datos_pendientes, entrada->contenido, entrada->cantidad);
        proceso->stdin_cantidad_pendiente = entrada->cantidad;
        proceso->stdin_escritura_pendiente = true;
    } else {
        proceso->io_operacion_memoria_en_curso = true;
    }
    pthread_mutex_unlock(&mutex_planificacion);

    if (guardar_hasta_dessuspender) {
        /* La IO ya terminó, pero la escritura se realizará inmediatamente
         * después de restaurar los segmentos desde SWAP. */
        desbloquear_proceso(proceso, false);
        solicitar_planificacion_mediano();
        return;
    }

    t_codigo_operacion resultado = memoria_escribir(
        proceso->pid,
        proceso->io_direccion_logica,
        entrada->cantidad,
        entrada->contenido);

    pthread_mutex_lock(&mutex_planificacion);
    proceso->io_operacion_memoria_en_curso = false;
    pthread_cond_broadcast(&cond_estado_mediano);
    pthread_mutex_unlock(&mutex_planificacion);

    if (resultado == MEMORIA_OK) {
        completar_io(proceso->pid);
    } else if (resultado == SEGMENTATION_FAULT) {
        finalizar_proceso_scheduler(proceso, "Error: Segmentation Fault (SEG_FAULT)");
    } else {
        finalizar_proceso_scheduler(proceso, "Error al escribir el resultado de STDIN");
    }
}

static void completar_io(uint32_t pid) {
    t_process* proceso = obtener_por_pid(BLOCK, pid);
    if (proceso == NULL) proceso = obtener_por_pid(BLOCK_SUSP, pid);

    if (proceso == NULL || !proceso->io_pendiente) {
        log_warning(logger, "Fin de IO recibido para PID %u sin operación pendiente", pid);
        return;
    }

    limpiar_io_pendiente(proceso);
    desbloquear_proceso(proceso, true);
}

static void limpiar_io_pendiente(t_process* proceso) {
    pthread_mutex_lock(&mutex_planificacion);
    proceso->io_pendiente = false;
    proceso->io_enviada = false;
    proceso->io_tipo = IO_TIPO_INVALIDO;
    proceso->io_direccion_logica = 0;
    proceso->io_tamanio = 0;
    proceso->stdin_escritura_pendiente = false;
    free(proceso->stdin_datos_pendientes);
    proceso->stdin_datos_pendientes = NULL;
    proceso->stdin_cantidad_pendiente = 0;
    free(proceso->stdout_datos_pendientes);
    proceso->stdout_datos_pendientes = NULL;
    proceso->stdout_cantidad_pendiente = 0;
    pthread_mutex_unlock(&mutex_planificacion);
}
