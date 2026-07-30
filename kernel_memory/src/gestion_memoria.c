#include "../include/gestion_memoria.h"

#include <errno.h>
#include <poll.h>

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%% INICIALIZACION Y FUNCIONES LISTA %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

//Inicializar lista y su semaforo
t_lista* inicializarListaYSemaforo()
{
    //Cada lista tiene su mutex y su respectiva lista
    t_lista* listaGenerica = malloc(sizeof(t_lista));
    listaGenerica->lista = list_create();
    pthread_mutex_init(&(listaGenerica->mutex), NULL);
    return listaGenerica;
}


void destruirListaYSemaforo(t_lista* listaGenerica)
{
    // Destruir la lista
    list_destroy(listaGenerica->lista);

    // Destruir el mutex
    pthread_mutex_destroy(&(listaGenerica->mutex));

    // Liberar la memoria de la estructura
    free(listaGenerica);
}

int tamanio_lista(t_lista* lista) {
    pthread_mutex_lock(&lista->mutex);
    int size = list_size(lista->lista);
    pthread_mutex_unlock(&lista->mutex);
    return size;
}

void agregar_a_lista(t_lista* lista, void* elemento) {
    pthread_mutex_lock(&lista->mutex);
    list_add(lista->lista, elemento);
    pthread_mutex_unlock(&lista->mutex);
}

void* sacar_de_lista(t_lista* lista, int posicion){
    if(posicion == -1) return NULL;
    pthread_mutex_lock(&lista->mutex);
    void* elemento = list_remove(lista->lista, posicion);
    pthread_mutex_unlock(&lista->mutex);
    return elemento;
}

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%STICKS%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

static void* monitorear_conexion_stick(void* arg) {
    t_memory_stick* stick = arg;
    log_debug(logger, "Monitor de Memory Stick %d iniciado sobre fd=%d", stick->id, stick->fd);

    while (true) {
        pthread_mutex_lock(&stick->mutex_fd);
        bool conectado = stick->conectado;
        int fd = stick->fd;
        pthread_mutex_unlock(&stick->mutex_fd);
        if (!conectado || fd < 0) break;

        struct pollfd pfd = {
            .fd = fd,
            .events = POLLIN
#ifdef POLLRDHUP
                      | POLLRDHUP
#endif
        };
        int resultado = poll(&pfd, 1, 250);
        if (resultado < 0) {
            if (errno == EINTR) continue;
            desconectar_stick(fd);
            break;
        }
        if (resultado == 0) continue;

        bool desconectado = (pfd.revents & (POLLHUP | POLLERR | POLLNVAL)) != 0;
#ifdef POLLRDHUP
        desconectado = desconectado || (pfd.revents & POLLRDHUP) != 0;
#endif
        if (!desconectado && (pfd.revents & POLLIN)) {
            /* Un cierre ordenado puede reportarse únicamente como POLLIN.
             * Se usa MSG_PEEK bajo el mismo mutex de las operaciones para no
             * consumir una respuesta que pertenezca a leer/escribir. */
            char byte;
            pthread_mutex_lock(&stick->mutex_fd);
            if (stick->conectado && stick->fd == fd) {
                ssize_t leidos = recv(fd, &byte, 1, MSG_PEEK | MSG_DONTWAIT);
                if (leidos == 0 ||
                    (leidos < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR))
                    desconectado = true;
            }
            pthread_mutex_unlock(&stick->mutex_fd);
        }
        if (desconectado) {
            log_debug(logger, "Monitor detectó desconexión del Memory Stick %d: revents=0x%x", stick->id, pfd.revents);
            desconectar_stick(fd);
            break;
        }
    }

    return NULL;
}

void registrar_stick(int fd, uint32_t tamanio, const char* ip, const char* puerto) {
    t_memory_stick* stick = malloc(sizeof(t_memory_stick));
    stick->fd = fd;
    stick->tamanio = tamanio;
    stick->ip = strdup(ip);
    stick->puerto = strdup(puerto);
    stick->conectado = true;
    pthread_mutex_init(&stick->mutex_fd, NULL);

    // Se agregan al final: su base es el tamaño total previo.
    pthread_mutex_lock(&lista_sticks->mutex);
    stick->id = list_size(lista_sticks->lista);
    stick->base = tamanio_memoria_total;
    list_add(lista_sticks->lista, stick);
    tamanio_memoria_total += tamanio;
    pthread_mutex_unlock(&lista_sticks->mutex);

    log_info(logger, "## Memory Stick %d registrada (%u bytes). Memoria total actual: %u bytes", stick->id, tamanio, tamanio_memoria_total);

    // Notifico a todas las CPUs conectadas
    notificar_todas_cpus(stick, MEMORY_STICK_ALTA);

    // Notifico al Kernel Scheduler
    if (fd_kernel_scheduler != -1) {
        t_buffer* buffer = buffer_create(sizeof(uint32_t));
        buffer_add_uint32(buffer, tamanio_memoria_total);
        t_paquete* paquete = paquete_create(MEMORIA_AMPLIADA, buffer);
        pthread_mutex_lock(&mutex_fd_kernel_scheduler);
        int enviados = paquete_send(paquete, fd_kernel_scheduler);
        pthread_mutex_unlock(&mutex_fd_kernel_scheduler);
        if (enviados <= 0) {
            log_error(logger, "No se pudo notificar al Scheduler.");
        }
        paquete_destroy(paquete);
    }

    log_info(logger, "Notificado al Kernel Scheduler: Memoria ampliada.");

    pthread_t monitor;
    if (pthread_create(&monitor, NULL, monitorear_conexion_stick, stick) == 0) {
        pthread_detach(monitor);
    } else {
        log_warning(logger, "No se pudo iniciar el monitor del Memory Stick %d", stick->id);
    }
}

// int buscar_posicion_stick_por_fd(int fd) {
//     for (int i = 0; i < list_size(lista_sticks->lista); i++) {
//         t_memory_stick* stick = list_get(lista_sticks->lista, i);
//         if (stick->fd == fd) {
//             return i;
//         }
//     }
//     return -1;
// }

// Marca el stick como desconectado sin liberar su metadata. Esto evita que
// una operación que ya había obtenido el puntero use memoria liberada.
static t_memory_stick* marcar_stick_desconectado(int fd) {
    t_memory_stick* encontrado = NULL;

    pthread_mutex_lock(&lista_sticks->mutex);
    for (int i = 0; i < list_size(lista_sticks->lista); i++) {
        t_memory_stick* stick = list_get(lista_sticks->lista, i);
        if (stick->fd != fd || !stick->conectado) continue;

        pthread_mutex_lock(&stick->mutex_fd);
        if (stick->conectado && stick->fd == fd) {
            stick->conectado = false;
            stick->fd = -1;
            if (tamanio_memoria_total >= stick->tamanio)
                tamanio_memoria_total -= stick->tamanio;
            encontrado = stick;
        }
        pthread_mutex_unlock(&stick->mutex_fd);
        break;
    }
    pthread_mutex_unlock(&lista_sticks->mutex);

    return encontrado;
}

void desconectar_stick(int fd) {
    t_memory_stick* stick = marcar_stick_desconectado(fd);

    if (stick == NULL) return;

    shutdown(fd, SHUT_RDWR);
    close(fd);

    // Se informa la baja a las CPUs y la corrupción al Scheduler.
    notificar_todas_cpus(stick, MEMORY_STICK_BAJA);

    if (fd_kernel_scheduler != -1) {
        t_paquete* paquete = paquete_create(MEMORIA_CORRUPTA, buffer_create(0));
        pthread_mutex_lock(&mutex_fd_kernel_scheduler);
        int enviados = paquete_send(paquete, fd_kernel_scheduler);
        pthread_mutex_unlock(&mutex_fd_kernel_scheduler);
        if (enviados <= 0)
            log_error(logger, "No se pudo notificar memoria corrupta al Scheduler");
        paquete_destroy(paquete);
    }

    /* El Scheduler es quien finaliza los Procesos ante BSOD. Kernel Memory
     * conserva sus estructuras hasta recibir esas finalizaciones, evitando
     * carreras con CPUs o peticiones ya iniciadas. */
    log_info(logger, "## Memory Stick desconectada - FD: %d. Memoria corrupta.", fd);
}

t_memory_stick* obtener_stick_por_direccion(uint32_t dir_fisica) {
    t_memory_stick* encontrado = NULL;
    pthread_mutex_lock(&lista_sticks->mutex);
    for (int i = 0; i < list_size(lista_sticks->lista); i++) {
        t_memory_stick* stick = list_get(lista_sticks->lista, i);
        if (!stick->conectado) continue;
        uint64_t fin = (uint64_t) stick->base + stick->tamanio;
        if (dir_fisica >= stick->base && (uint64_t) dir_fisica < fin) {
            encontrado = stick;
            break;
        }
    }
    pthread_mutex_unlock(&lista_sticks->mutex);
    return encontrado;
}

uint32_t obtener_offset_stick(t_memory_stick* stick) {
    return stick->base;
}

static bool rango_memoria_valido(uint32_t dir_fisica, uint32_t tamanio) {
    if (tamanio == 0) return true;
    uint64_t fin = (uint64_t) dir_fisica + tamanio;
    return fin <= tamanio_memoria_total;
}

void* leer_de_stick(uint32_t dir_fisica, uint32_t tamanio) {
    if (tamanio == 0) return calloc(1, 1);
    if (!rango_memoria_valido(dir_fisica, tamanio)) {
        log_error(logger, "Lectura fuera de memoria: dir=%u tamanio=%u total=%u",
                  dir_fisica, tamanio, tamanio_memoria_total);
        return NULL;
    }

    void* resultado = malloc(tamanio);
    if (resultado == NULL) return NULL;

    uint32_t bytes_leidos = 0;
    while (bytes_leidos < tamanio) {
        uint32_t direccion_actual = dir_fisica + bytes_leidos;
        t_memory_stick* stick = obtener_stick_por_direccion(direccion_actual);
        if (stick == NULL) {
            free(resultado);
            return NULL;
        }

        uint32_t dir_local = direccion_actual - stick->base;
        uint32_t disponibles = stick->tamanio - dir_local;
        uint32_t a_leer = tamanio - bytes_leidos;
        if (a_leer > disponibles) a_leer = disponibles;

        t_leer_stick* solicitud = leer_stick_create(dir_local, a_leer);
        t_paquete* pedido = paquete_create(LEER_STICK, leer_stick_serializar(solicitud));

        pthread_mutex_lock(&stick->mutex_fd);
        int fd_stick = stick->fd;
        bool conectado = stick->conectado && fd_stick >= 0;
        int enviados = conectado ? paquete_send(pedido, fd_stick) : -1;
        t_paquete* respuesta = enviados > 0 ? paquete_recv(fd_stick) : NULL;
        pthread_mutex_unlock(&stick->mutex_fd);

        paquete_destroy(pedido);
        leer_stick_destroy(solicitud);

        if (respuesta == NULL) {
            free(resultado);
            if (fd_stick >= 0) desconectar_stick(fd_stick);
            return NULL;
        }

        bool respuesta_valida = respuesta->codigo_operacion == MEMORIA_OK &&
                                respuesta->buffer != NULL &&
                                respuesta->buffer->size == a_leer;
        if (!respuesta_valida) {
            log_error(logger, "Respuesta inválida del Memory Stick %d al leer %u bytes",
                      stick->id, a_leer);
            paquete_destroy(respuesta);
            free(resultado);
            return NULL;
        }

        buffer_read(respuesta->buffer, (char*) resultado + bytes_leidos, a_leer);
        paquete_destroy(respuesta);
        bytes_leidos += a_leer;
    }

    return resultado;
}

int escribir_en_stick(uint32_t dir_fisica, uint32_t tamanio, void* datos) {
    if (tamanio == 0) return 0;
    if (datos == NULL || !rango_memoria_valido(dir_fisica, tamanio)) {
        log_error(logger, "Escritura fuera de memoria o sin datos: dir=%u tamanio=%u total=%u",
                  dir_fisica, tamanio, tamanio_memoria_total);
        return -1;
    }

    uint32_t bytes_escritos = 0;
    while (bytes_escritos < tamanio) {
        uint32_t direccion_actual = dir_fisica + bytes_escritos;
        t_memory_stick* stick = obtener_stick_por_direccion(direccion_actual);
        if (stick == NULL) return -1;

        uint32_t dir_local = direccion_actual - stick->base;
        uint32_t disponibles = stick->tamanio - dir_local;
        uint32_t a_escribir = tamanio - bytes_escritos;
        if (a_escribir > disponibles) a_escribir = disponibles;

        t_escribir_stick* solicitud = escribir_stick_create(
            dir_local, a_escribir, (char*) datos + bytes_escritos);
        t_paquete* pedido = paquete_create(
            ESCRIBIR_STICK, escribir_stick_serializar(solicitud));

        pthread_mutex_lock(&stick->mutex_fd);
        int fd_stick = stick->fd;
        bool conectado = stick->conectado && fd_stick >= 0;
        int enviados = conectado ? paquete_send(pedido, fd_stick) : -1;
        t_paquete* respuesta = enviados > 0 ? paquete_recv(fd_stick) : NULL;
        pthread_mutex_unlock(&stick->mutex_fd);

        paquete_destroy(pedido);
        escribir_stick_destroy(solicitud);

        if (respuesta == NULL) {
            if (fd_stick >= 0) desconectar_stick(fd_stick);
            return -1;
        }

        bool ok = respuesta->codigo_operacion == MEMORIA_OK;
        paquete_destroy(respuesta);
        if (!ok) {
            log_error(logger, "Memory Stick %d rechazó escritura de %u bytes",
                      stick->id, a_escribir);
            return -1;
        }

        bytes_escritos += a_escribir;
    }

    return 0;
}

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%KERNEL%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

int crear_proceso(uint32_t pid, char* path_instrucciones) {
    if (path_instrucciones == NULL || access(path_instrucciones, R_OK) != 0) {
        log_error(logger, "No se puede leer el pseudocódigo del PID %u: %s",
                  pid, path_instrucciones != NULL ? path_instrucciones : "(null)");
        return -1;
    }
    if (buscar_proceso_por_pid(pid) != NULL) {
        log_error(logger, "Ya existe un proceso con PID %u", pid);
        return -1;
    }

    t_proceso* proceso = calloc(1, sizeof(t_proceso));
    if (proceso == NULL) return -1;

    proceso->path_instrucciones = strdup(path_instrucciones);
    proceso->contexto_ejecucion = contexto_ejecucion_create(pid);
    if (proceso->path_instrucciones == NULL || proceso->contexto_ejecucion == NULL) {
        free(proceso->path_instrucciones);
        if (proceso->contexto_ejecucion != NULL)
            contexto_ejecucion_destroy(proceso->contexto_ejecucion);
        free(proceso);
        return -1;
    }

    agregar_a_lista(lista_procesos, proceso);
    return 0;
}

int finalizar_proceso(uint32_t pid) {
    pthread_mutex_lock(&lista_procesos->mutex);
    
    int posicion = -1;
    for (int i = 0; i < list_size(lista_procesos->lista); i++) {
        t_proceso* p = list_get(lista_procesos->lista, i);
        if (p->contexto_ejecucion->pid == pid) {
            posicion = i;
            break;
        }
    }
    
    if (posicion != -1) {
        t_proceso* proceso = list_remove(lista_procesos->lista, posicion);
        pthread_mutex_unlock(&lista_procesos->mutex);
        destruir_proceso(proceso);
        return 0;
    }
    pthread_mutex_unlock(&lista_procesos->mutex);
    return -1;
}

static void liberar_swap_de_segmento(t_segmento* segmento) {
    if (segmento == NULL || segmento->bloques_swap == NULL) return;
    for (uint32_t i = 0; i < segmento->num_bloques_swap; i++) {
        liberar_bloque_swap(segmento->bloques_swap[i]);
    }
    free(segmento->bloques_swap);
    segmento->bloques_swap = NULL;
    segmento->num_bloques_swap = 0;
}

void destruir_segmento(t_segmento* segmento) {
    if (segmento == NULL) return;
    liberar_swap_de_segmento(segmento);
    free(segmento);
}

void destruir_proceso(t_proceso* proceso) {
    if (proceso == NULL) return;
    free(proceso->path_instrucciones);

    if (proceso->contexto_ejecucion != NULL) {
        t_list* tabla = proceso->contexto_ejecucion->tabla_segmentos;
        if (tabla != NULL) {
            list_destroy_and_destroy_elements(tabla, (void*) destruir_segmento);
            proceso->contexto_ejecucion->tabla_segmentos = list_create();
        }
        contexto_ejecucion_destroy(proceso->contexto_ejecucion);
    }
    free(proceso);
}

t_proceso* buscar_proceso_por_pid(uint32_t pid) {
    pthread_mutex_lock(&lista_procesos->mutex);
    t_proceso* encontrado = NULL;
    for (int i = 0; i < list_size(lista_procesos->lista); i++) {
        t_proceso* p = list_get(lista_procesos->lista, i);
        if (p->contexto_ejecucion->pid == pid) {
            encontrado = p;
            break;
        }
    }
    pthread_mutex_unlock(&lista_procesos->mutex);
    return encontrado;
}

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%CPU%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

int buscar_posicion_cpu_por_fd(int fd) {
    for (int i = 0; i < list_size(lista_cpus->lista); i++) {
        t_cpu* cpu = list_get(lista_cpus->lista, i);
        if (cpu->fd == fd) {
            return i;
        }
    }
    return -1;
}

char* obtener_instruccion(char* path, uint32_t pc) {
    FILE* archivo = fopen(path, "r");
    if (!archivo) return NULL;

    char* linea = NULL;
    size_t len = 0;
    uint32_t linea_actual = 0;

    while (getline(&linea, &len, archivo) != -1) {
        if (linea_actual == pc) {
            fclose(archivo);
            linea[strcspn(linea, "\n")] = '\0';
            return linea;
        }
        linea_actual++;
    }

    free(linea);
    fclose(archivo);
    return NULL;
}

void notificar_todas_cpus(t_memory_stick* stick, t_codigo_operacion operacion) {
    pthread_mutex_lock(&lista_cpus->mutex);
    for (int i = 0; i < list_size(lista_cpus->lista); i++) {
        t_cpu* cpu = list_get(lista_cpus->lista, i);
        if (operacion == MEMORY_STICK_ALTA)
            notificacion_alta_stick_a_cpu(stick, cpu->fd);
        else
            notificacion_baja_stick_a_cpu(stick, cpu->fd);
    }
    pthread_mutex_unlock(&lista_cpus->mutex);
}

void notificacion_alta_stick_a_cpu(t_memory_stick* stick, int fd_cpu) {
    t_memory_stick_alta* alta = memory_stick_alta_create(stick->base, stick->tamanio,
                                                         stick->puerto, stick->ip);
    t_paquete* paquete = paquete_create(MEMORY_STICK_ALTA, memory_stick_alta_serializar(alta));
    pthread_mutex_lock(&mutex_envios_cpus);
    paquete_send(paquete, fd_cpu);
    pthread_mutex_unlock(&mutex_envios_cpus);
    paquete_destroy(paquete);
    memory_stick_alta_destroy(alta);
}

void notificacion_baja_stick_a_cpu(t_memory_stick* stick, int fd_cpu) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, stick->id);
    t_paquete* paquete = paquete_create(MEMORY_STICK_BAJA, buffer);
    pthread_mutex_lock(&mutex_envios_cpus);
    paquete_send(paquete, fd_cpu);
    pthread_mutex_unlock(&mutex_envios_cpus);
    paquete_destroy(paquete);
}

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%SWAP%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

void inicializar_bloques_swap(uint32_t cantidad) {
    pthread_mutex_lock(&mutex_swap_bloques);
    free(swap_bloques_libres);  // por si se llama dos veces
    swap_bloques_libres = malloc(cantidad * sizeof(bool));
    for (uint32_t i = 0; i < cantidad; i++)
        swap_bloques_libres[i] = true;
    pthread_mutex_unlock(&mutex_swap_bloques);
}

// Devuelve número de bloque libre, o -1 si no hay.
int32_t asignar_bloque_swap() {
    pthread_mutex_lock(&mutex_swap_bloques);
    for (uint32_t i = 0; i < swap_cant_bloques; i++) {
        if (swap_bloques_libres[i]) {
            swap_bloques_libres[i] = false;
            pthread_mutex_unlock(&mutex_swap_bloques);
            return (int32_t) i;
        }
    }
    pthread_mutex_unlock(&mutex_swap_bloques);
    return -1;
}

void liberar_bloque_swap(uint32_t numero) {
    pthread_mutex_lock(&mutex_swap_bloques);
    if (numero < swap_cant_bloques) {
        swap_bloques_libres[numero] = true;
    }
    pthread_mutex_unlock(&mutex_swap_bloques);
}

// Devuelve malloc'd con block_size bytes, o NULL si falla.
void* leer_bloque_de_swap(uint32_t numero_bloque) {
    if (fd_swap == -1 || numero_bloque >= swap_cant_bloques || swap_block_size == 0)
        return NULL;

    pthread_mutex_lock(&mutex_fd_swap);
    int socket_swap = fd_swap;

    t_leer_bloque_swap* pedido = leer_bloque_swap_create(numero_bloque);
    t_paquete* pkt = paquete_create(LEER_BLOQUE_SWAP, leer_bloque_swap_serializar(pedido));
    int enviados = paquete_send(pkt, socket_swap);
    paquete_destroy(pkt);
    leer_bloque_swap_destroy(pedido);

    t_paquete* resp = enviados > 0 ? paquete_recv(socket_swap) : NULL;
    if (resp == NULL) {
        if (fd_swap == socket_swap) fd_swap = -1;
        pthread_mutex_unlock(&mutex_fd_swap);
        close(socket_swap);
        log_error(logger, "SWAP se desconectó durante lectura del bloque %u", numero_bloque);
        return NULL;
    }

    if (resp->codigo_operacion != RESPUESTA_SWAP) {
        pthread_mutex_unlock(&mutex_fd_swap);
        log_error(logger, "SWAP respondió código inesperado: %d", resp->codigo_operacion);
        paquete_destroy(resp);
        return NULL;
    }

    t_respuesta_swap* r = respuesta_swap_deserializar(resp->buffer);
    paquete_destroy(resp);
    pthread_mutex_unlock(&mutex_fd_swap);

    if (r == NULL || !r->exitoso || r->datos == NULL || r->tamanio != swap_block_size) {
        respuesta_swap_destroy(r);
        return NULL;
    }

    void* datos = malloc(swap_block_size);
    if (datos != NULL) memcpy(datos, r->datos, swap_block_size);
    respuesta_swap_destroy(r);
    return datos;
}

// Devuelve 0 si ok, -1 si falla.
// datos debe tener exactamente swap_block_size bytes (con padding si hace falta).
int escribir_bloque_en_swap(uint32_t numero_bloque, void* datos) {
    if (fd_swap == -1 || datos == NULL || numero_bloque >= swap_cant_bloques ||
        swap_block_size == 0)
        return -1;

    pthread_mutex_lock(&mutex_fd_swap);
    int socket_swap = fd_swap;

    t_escribir_bloque_swap* pedido = escribir_bloque_swap_create(
        numero_bloque, swap_block_size, datos);
    t_paquete* pkt = paquete_create(
        ESCRIBIR_BLOQUE_SWAP, escribir_bloque_swap_serializar(pedido));
    int enviados = paquete_send(pkt, socket_swap);
    paquete_destroy(pkt);
    escribir_bloque_swap_destroy(pedido);

    t_paquete* resp = enviados > 0 ? paquete_recv(socket_swap) : NULL;
    if (resp == NULL) {
        if (fd_swap == socket_swap) fd_swap = -1;
        pthread_mutex_unlock(&mutex_fd_swap);
        close(socket_swap);
        log_error(logger, "SWAP se desconectó durante escritura del bloque %u", numero_bloque);
        return -1;
    }

    if (resp->codigo_operacion != RESPUESTA_SWAP) {
        pthread_mutex_unlock(&mutex_fd_swap);
        log_error(logger, "SWAP respondió código inesperado: %d", resp->codigo_operacion);
        paquete_destroy(resp);
        return -1;
    }

    t_respuesta_swap* r = respuesta_swap_deserializar(resp->buffer);
    paquete_destroy(resp);
    pthread_mutex_unlock(&mutex_fd_swap);

    int resultado = (r != NULL && r->exitoso && r->tamanio == 0) ? 0 : -1;
    respuesta_swap_destroy(r);
    return resultado;
}

int suspender_proceso(uint32_t pid) {
    if (fd_swap == -1 || swap_block_size == 0 || swap_bloques_libres == NULL) {
        log_error(logger, "No hay SWAP operativo — no se puede suspender PID %u", pid);
        return -1;
    }

    t_proceso* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) return -1;

    t_list* segmentos = proceso->contexto_ejecucion->tabla_segmentos;
    uint32_t bloques_necesarios = 0;
    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* seg = list_get(segmentos, i);
        if (!seg->suspendido)
            bloques_necesarios += (seg->limite + swap_block_size - 1) / swap_block_size;
    }
    if (bloques_necesarios == 0) return 0;

    pthread_mutex_lock(&mutex_swap_bloques);
    uint32_t libres = 0;
    for (uint32_t i = 0; i < swap_cant_bloques; i++)
        if (swap_bloques_libres[i]) libres++;
    pthread_mutex_unlock(&mutex_swap_bloques);

    if (libres < bloques_necesarios) {
        log_error(logger,
                  "Sin espacio en SWAP para suspender PID %u (necesita %u, hay %u libres)",
                  pid, bloques_necesarios, libres);
        return -1;
    }

    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* seg = list_get(segmentos, i);
        if (seg->suspendido) continue;

        uint32_t num_bloques = (seg->limite + swap_block_size - 1) / swap_block_size;
        uint32_t* bloques = calloc(num_bloques, sizeof(uint32_t));
        if (bloques == NULL) return -1;

        uint32_t asignados = 0;
        for (; asignados < num_bloques; asignados++) {
            int32_t bloque = asignar_bloque_swap();
            if (bloque < 0) break;
            bloques[asignados] = (uint32_t) bloque;
        }
        if (asignados != num_bloques) {
            for (uint32_t b = 0; b < asignados; b++) liberar_bloque_swap(bloques[b]);
            free(bloques);
            return -1;
        }

        void* datos = leer_de_stick(seg->base, seg->limite);
        if (datos == NULL) {
            for (uint32_t b = 0; b < num_bloques; b++) liberar_bloque_swap(bloques[b]);
            free(bloques);
            return -1;
        }

        void* bloque_buf = calloc(1, swap_block_size);
        bool copiado = bloque_buf != NULL;
        for (uint32_t b = 0; copiado && b < num_bloques; b++) {
            uint32_t offset = b * swap_block_size;
            uint32_t a_copiar = seg->limite - offset;
            if (a_copiar > swap_block_size) a_copiar = swap_block_size;
            memset(bloque_buf, 0, swap_block_size);
            memcpy(bloque_buf, (char*) datos + offset, a_copiar);
            copiado = escribir_bloque_en_swap(bloques[b], bloque_buf) == 0;
        }
        free(bloque_buf);
        free(datos);

        if (!copiado) {
            for (uint32_t b = 0; b < num_bloques; b++) liberar_bloque_swap(bloques[b]);
            free(bloques);
            return -1;
        }

        seg->bloques_swap = bloques;
        seg->num_bloques_swap = num_bloques;
        seg->base = 0;
        seg->suspendido = true;

        log_info(logger, "## Segmento %u del PID %u suspendido a SWAP (%u bloques)",
                 seg->id, pid, num_bloques);
    }
    return 0;
}

typedef struct {
    t_segmento* segmento;
    uint32_t base_reservada;
} t_reserva_segmento;

static void rollback_reservas(t_list* reservas) {
    for (int i = 0; i < list_size(reservas); i++) {
        t_reserva_segmento* reserva = list_get(reservas, i);
        reserva->segmento->base = 0;
        reserva->segmento->suspendido = true;
    }
}

static void destruir_reserva(void* elemento) {
    free(elemento);
}

int dessuspender_proceso(uint32_t pid) {
    if (fd_swap == -1 || swap_block_size == 0) {
        log_error(logger, "No hay SWAP operativo — no se puede des-suspender PID %u", pid);
        return -1;
    }

    t_proceso* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) return -1;

    t_list* segmentos = proceso->contexto_ejecucion->tabla_segmentos;
    t_list* reservas = list_create();

    /* El enunciado exige des-suspender sin provocar compactación. Marcamos
     * temporalmente cada reserva como ocupada para que el siguiente segmento
     * no reutilice el mismo hueco. */
    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* seg = list_get(segmentos, i);
        if (!seg->suspendido) continue;

        uint32_t base_encontrada = 0;
        if (!buscar_hueco_para_tamanio_sin_compactar(seg->limite, &base_encontrada)) {
            rollback_reservas(reservas);
            list_destroy_and_destroy_elements(reservas, destruir_reserva);
            log_error(logger, "Sin espacio contiguo para des-suspender PID %u (segmento %u)",
                      pid, seg->id);
            return -1;
        }

        t_reserva_segmento* reserva = malloc(sizeof(t_reserva_segmento));
        if (reserva == NULL) {
            rollback_reservas(reservas);
            list_destroy_and_destroy_elements(reservas, destruir_reserva);
            return -1;
        }
        reserva->segmento = seg;
        reserva->base_reservada = base_encontrada;
        list_add(reservas, reserva);

        seg->base = base_encontrada;
        seg->suspendido = false;
    }

    /* Copiamos todos los segmentos antes de liberar un solo bloque de SWAP.
     * Así una falla permite volver al estado suspendido sin perder datos. */
    bool restaurado = true;
    for (int i = 0; restaurado && i < list_size(reservas); i++) {
        t_reserva_segmento* reserva = list_get(reservas, i);
        t_segmento* seg = reserva->segmento;

        for (uint32_t b = 0; restaurado && b < seg->num_bloques_swap; b++) {
            void* leido = leer_bloque_de_swap(seg->bloques_swap[b]);
            if (leido == NULL) {
                restaurado = false;
                break;
            }

            uint32_t offset = b * swap_block_size;
            uint32_t a_escribir = seg->limite - offset;
            if (a_escribir > swap_block_size) a_escribir = swap_block_size;
            restaurado = escribir_en_stick(seg->base + offset, a_escribir, leido) == 0;
            free(leido);
        }
    }

    if (!restaurado) {
        rollback_reservas(reservas);
        list_destroy_and_destroy_elements(reservas, destruir_reserva);
        return -1;
    }

    for (int i = 0; i < list_size(reservas); i++) {
        t_reserva_segmento* reserva = list_get(reservas, i);
        t_segmento* seg = reserva->segmento;
        liberar_swap_de_segmento(seg);
        log_info(logger, "## Segmento %u del PID %u restaurado de SWAP a base %u",
                 seg->id, pid, seg->base);
    }

    list_destroy_and_destroy_elements(reservas, destruir_reserva);
    return 0;
}
