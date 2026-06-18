#include "../include/gestion_memoria.h"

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

void registrar_stick(int fd, uint32_t tamanio) {
    t_memory_stick* stick = malloc(sizeof(t_memory_stick));
    stick->fd = fd;
    stick->tamanio = tamanio;
    pthread_mutex_init(&stick->mutex_fd, NULL);

    // Agrego a la lista y aumento tamaño de memoria
    pthread_mutex_lock(&lista_sticks->mutex);
    stick->id = list_size(lista_sticks->lista);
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
        if (paquete_send(paquete, fd_kernel_scheduler) <= 0) {
            log_error(logger, "No se pudo notificar al Scheduler.");
        }
        paquete_destroy(paquete);
    }

    log_info(logger, "Notificado al Kernel Scheduler: Memoria ampliada.");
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

// Busco y remuevo en un solo paso atómico (sin hueco entre buscar y sacar).
// Devuelvo NULL si el fd ya no corresponde a ningún stick registrado.
static t_memory_stick* sacar_stick_por_fd(int fd) {
    pthread_mutex_lock(&lista_sticks->mutex);
    t_memory_stick* encontrado = NULL;
    for (int i = 0; i < list_size(lista_sticks->lista); i++) {
        t_memory_stick* stick = list_get(lista_sticks->lista, i);
        if (stick->fd == fd) {
            encontrado = list_remove(lista_sticks->lista, i);
            tamanio_memoria_total -= encontrado->tamanio;
            break;
        }
    }
    pthread_mutex_unlock(&lista_sticks->mutex);
    return encontrado;
}

void desconectar_stick(int fd) {
    // Busco posicion stick por su fd y lo saco de la lista
    t_memory_stick* stick = sacar_stick_por_fd(fd);

    if (stick == NULL) {
        log_error(logger, "Stick desconectado previamente.");
    }

    // Notifico a todas las CPUs conectadaS
    notificar_todas_cpus(stick, MEMORY_STICK_BAJA);

    // Notifico al Kernel Scheduler
    if (fd_kernel_scheduler != -1) {
        t_buffer* buffer = buffer_create(0);
        t_paquete* paquete = paquete_create(MEMORIA_CORRUPTA, buffer);
        if (paquete_send(paquete, fd_kernel_scheduler) <= 0) {
            log_error(logger, "No se pudo notificar al Scheduler.");
        }
        paquete_destroy(paquete);
    }

    // Finalizo todos los procesos
    pthread_mutex_lock(&lista_procesos->mutex);
    list_destroy_and_destroy_elements(lista_procesos->lista, (void*) destruir_proceso);
    lista_procesos->lista = list_create();
    pthread_mutex_unlock(&lista_procesos->mutex);

    log_info(logger, "## Memory Stick desconectada - FD: %d. Memoria corrupta.", fd);
}

t_memory_stick* obtener_stick_por_direccion(uint32_t dir_fisica) {
    uint32_t offset = 0;
    for (int i = 0; i < list_size(lista_sticks->lista); i++) {
        t_memory_stick* stick = list_get(lista_sticks->lista, i);
        if (dir_fisica < offset + stick->tamanio)
            return stick;
        offset += stick->tamanio;
    }
    return NULL;
}

uint32_t obtener_offset_stick(t_memory_stick* stick) {
    uint32_t offset = 0;
    for (int i = 0; i < list_size(lista_sticks->lista); i++) {
        t_memory_stick* s = list_get(lista_sticks->lista, i);
        if (s->id == stick->id) break;
        offset += s->tamanio;
    }
    return offset;
}

void* leer_de_stick(uint32_t dir_fisica, uint32_t tamanio) {
    t_memory_stick* stick = obtener_stick_por_direccion(dir_fisica);
    if (stick == NULL) return NULL;
    uint32_t dir_local = dir_fisica - obtener_offset_stick(stick);

    pthread_mutex_lock(&stick->mutex_fd);

    // Armo pedido con TAD
    t_leer_stick* ls = leer_stick_create(dir_local, tamanio);
    t_paquete* pedido = paquete_create(LEER_STICK, leer_stick_serializar(ls));
    paquete_send(pedido, stick->fd);
    paquete_destroy(pedido);
    leer_stick_destroy(ls);

    // Recibo respuesta
    t_paquete* respuesta = paquete_recv(stick->fd);
    if (respuesta == NULL) {
        pthread_mutex_unlock(&stick->mutex_fd);
        desconectar_stick(stick->fd);
        return NULL;
    }
    if (respuesta->codigo_operacion != MEMORIA_OK) {
        paquete_destroy(respuesta);
        pthread_mutex_unlock(&stick->mutex_fd);
        return NULL;
    }

    void* datos = malloc(tamanio);
    buffer_read(respuesta->buffer, datos, tamanio);
    paquete_destroy(respuesta);
    pthread_mutex_unlock(&stick->mutex_fd);

    return datos;
}

int escribir_en_stick(uint32_t dir_fisica, uint32_t tamanio, void* datos) {
    t_memory_stick* stick = obtener_stick_por_direccion(dir_fisica);
    if (stick == NULL) return -1;
    uint32_t dir_local = dir_fisica - obtener_offset_stick(stick);

    pthread_mutex_lock(&stick->mutex_fd);

    // Armo pedido con TAD
    t_escribir_stick* es = escribir_stick_create(dir_local, tamanio, datos);
    t_paquete* pedido = paquete_create(ESCRIBIR_STICK, escribir_stick_serializar(es));
    paquete_send(pedido, stick->fd);
    paquete_destroy(pedido);
    escribir_stick_destroy(es);

    // Recibo respuesta
    t_paquete* respuesta = paquete_recv(stick->fd);
    if (respuesta == NULL) {
        pthread_mutex_unlock(&stick->mutex_fd);
        desconectar_stick(stick->fd);
        return -1;
    }
    int resultado = (respuesta->codigo_operacion == MEMORIA_OK) ? 0 : -1;
    paquete_destroy(respuesta);
    pthread_mutex_unlock(&stick->mutex_fd);
    
    return resultado;
}

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%KERNEL%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

int crear_proceso(uint32_t pid, char* path_instrucciones) {
    t_proceso* proceso = malloc(sizeof(t_proceso));

    proceso->path_instrucciones = strdup(path_instrucciones);
    proceso->contexto_ejecucion = contexto_ejecucion_create(pid);
    
    agregar_a_lista(lista_procesos, proceso);
    
    return 0; // TODO Check 3 - Retornar -1 o -2 según el tipo de error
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

void destruir_proceso(t_proceso* proceso) {
    free(proceso->path_instrucciones);
    list_destroy_and_destroy_elements(proceso->contexto_ejecucion->tabla_segmentos, free);
    contexto_ejecucion_destroy(proceso->contexto_ejecucion);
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
    t_notificacion_stick* notificacion_stick = notificacion_stick_create(stick->id, stick->tamanio);
    t_paquete* paquete = paquete_create(MEMORY_STICK_ALTA, notificacion_stick_serializar(notificacion_stick));
    paquete_send(paquete, fd_cpu);
    paquete_destroy(paquete);
    notificacion_stick_destroy(notificacion_stick);
}

void notificacion_baja_stick_a_cpu(t_memory_stick* stick, int fd_cpu) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, stick->id);
    t_paquete* paquete = paquete_create(MEMORY_STICK_BAJA, buffer);
    paquete_send(paquete, fd_cpu);
    paquete_destroy(paquete);
}