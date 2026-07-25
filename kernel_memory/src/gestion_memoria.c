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

void registrar_stick(int fd, uint32_t tamanio, char* ip, char* puerto) {
    t_memory_stick* stick = malloc(sizeof(t_memory_stick));
    stick->fd = fd;
    stick->tamanio = tamanio;
    stick->ip      = strdup(ip);
    stick->puerto  = strdup(puerto);
    pthread_mutex_init(&stick->mutex_fd, NULL);

    // Calculo base, agrego a la lista y aumento tamaño de memoria
    pthread_mutex_lock(&lista_sticks->mutex);
    uint32_t base = 0;
    for (int i = 0; i < list_size(lista_sticks->lista); i++) {
        t_memory_stick* s = list_get(lista_sticks->lista, i);
        base += s->tamanio;
    }
    stick->base = base;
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

// uint32_t obtener_offset_stick(t_memory_stick* stick) {
//     uint32_t offset = 0;
//     for (int i = 0; i < list_size(lista_sticks->lista); i++) {
//         t_memory_stick* s = list_get(lista_sticks->lista, i);
//         if (s->id == stick->id) break;
//         offset += s->tamanio;
//     }
//     return offset;
// }

uint32_t obtener_offset_stick(t_memory_stick* stick) {
    return stick->base;
}

// void* leer_de_stick(uint32_t dir_fisica, uint32_t tamanio) {
//     t_memory_stick* stick = obtener_stick_por_direccion(dir_fisica);
//     if (stick == NULL) return NULL;
//     uint32_t dir_local = dir_fisica - obtener_offset_stick(stick);

//     pthread_mutex_lock(&stick->mutex_fd);

//     // Armo pedido con TAD
//     t_leer_stick* ls = leer_stick_create(dir_local, tamanio);
//     t_paquete* pedido = paquete_create(LEER_STICK, leer_stick_serializar(ls));
//     paquete_send(pedido, stick->fd);
//     paquete_destroy(pedido);
//     leer_stick_destroy(ls);

//     // Recibo respuesta
//     t_paquete* respuesta = paquete_recv(stick->fd);
//     if (respuesta == NULL) {
//         pthread_mutex_unlock(&stick->mutex_fd);
//         desconectar_stick(stick->fd);
//         return NULL;
//     }
//     if (respuesta->codigo_operacion != MEMORIA_OK) {
//         paquete_destroy(respuesta);
//         pthread_mutex_unlock(&stick->mutex_fd);
//         return NULL;
//     }

//     void* datos = malloc(tamanio);
//     buffer_read(respuesta->buffer, datos, tamanio);
//     paquete_destroy(respuesta);
//     pthread_mutex_unlock(&stick->mutex_fd);

//     return datos;
// }

void* leer_de_stick(uint32_t dir_fisica, uint32_t tamanio) {
    void* resultado = malloc(tamanio);    // Buffer acumulador para todos los sticks
    uint32_t bytes_leidos = 0;            // Contador de progreso

    while (bytes_leidos < tamanio) {    
        t_memory_stick* stick = obtener_stick_por_direccion(dir_fisica + bytes_leidos);
        if (stick == NULL) { 
            free(resultado); 
            return NULL; 
        }   
        uint32_t dir_local = (dir_fisica + bytes_leidos) - obtener_offset_stick(stick);

        // Calcula cuánto leer de ESTE stick en esta iteración
        uint32_t bytes_en_este_stick = stick->tamanio - dir_local;
        uint32_t a_leer = (bytes_leidos + bytes_en_este_stick >= tamanio) ? tamanio - bytes_leidos : bytes_en_este_stick;

        pthread_mutex_lock(&stick->mutex_fd);  

        // Existía, ahora usa a_leer en vez de tamanio
        t_leer_stick* ls = leer_stick_create(dir_local, a_leer);
        t_paquete* pedido = paquete_create(LEER_STICK, leer_stick_serializar(ls));
        paquete_send(pedido, stick->fd);
        paquete_destroy(pedido);
        leer_stick_destroy(ls);

        t_paquete* respuesta = paquete_recv(stick->fd);
        if (respuesta == NULL) {
            pthread_mutex_unlock(&stick->mutex_fd);
            desconectar_stick(stick->fd);
            free(resultado);               
            return NULL;
        }
        if (respuesta->codigo_operacion != MEMORIA_OK) {
            paquete_destroy(respuesta);
            pthread_mutex_unlock(&stick->mutex_fd);
            free(resultado);             
            return NULL;
        }

        // Escribe en resultado+bytes_leidos en vez de datos desde 0
        buffer_read(respuesta->buffer, (char*)resultado + bytes_leidos, a_leer);
        paquete_destroy(respuesta);
        pthread_mutex_unlock(&stick->mutex_fd);

        bytes_leidos += a_leer;            // Avanza el contador
    }

    return resultado;                      
}

// int escribir_en_stick(uint32_t dir_fisica, uint32_t tamanio, void* datos) {
//     t_memory_stick* stick = obtener_stick_por_direccion(dir_fisica);
//     if (stick == NULL) return -1;
//     uint32_t dir_local = dir_fisica - obtener_offset_stick(stick);

//     pthread_mutex_lock(&stick->mutex_fd);

//     // Armo pedido con TAD
//     t_escribir_stick* es = escribir_stick_create(dir_local, tamanio, datos);
//     t_paquete* pedido = paquete_create(ESCRIBIR_STICK, escribir_stick_serializar(es));
//     paquete_send(pedido, stick->fd);
//     paquete_destroy(pedido);
//     escribir_stick_destroy(es);

//     // Recibo respuesta
//     t_paquete* respuesta = paquete_recv(stick->fd);
//     if (respuesta == NULL) {
//         pthread_mutex_unlock(&stick->mutex_fd);
//         desconectar_stick(stick->fd);
//         return -1;
//     }
//     int resultado = (respuesta->codigo_operacion == MEMORIA_OK) ? 0 : -1;
//     paquete_destroy(respuesta);
//     pthread_mutex_unlock(&stick->mutex_fd);
    
//     return resultado;
// }

int escribir_en_stick(uint32_t dir_fisica, uint32_t tamanio, void* datos) {
    uint32_t bytes_escritos = 0;           // Contador

    while (bytes_escritos < tamanio) {     // Loop

        // Existían, ahora usan dir_fisica + bytes_escritos
        t_memory_stick* stick = obtener_stick_por_direccion(dir_fisica + bytes_escritos);
        if (stick == NULL) return -1;      
        uint32_t dir_local = (dir_fisica + bytes_escritos) - obtener_offset_stick(stick);

        // Calcula cuánto escribir en ESTE stick
        uint32_t bytes_en_este_stick = stick->tamanio - dir_local;
        uint32_t a_escribir = (bytes_escritos + bytes_en_este_stick >= tamanio) ? tamanio - bytes_escritos : bytes_en_este_stick;

        pthread_mutex_lock(&stick->mutex_fd);

        // Existía, ahora usa a_escribir y datos+bytes_escritos en vez de tamanio y datos
        t_escribir_stick* es = escribir_stick_create(dir_local, a_escribir, (char*)datos + bytes_escritos);
        t_paquete* pedido = paquete_create(ESCRIBIR_STICK, escribir_stick_serializar(es));
        paquete_send(pedido, stick->fd);
        paquete_destroy(pedido);
        escribir_stick_destroy(es);

        t_paquete* respuesta = paquete_recv(stick->fd);
        if (respuesta == NULL) {
            pthread_mutex_unlock(&stick->mutex_fd);
            desconectar_stick(stick->fd);
            return -1;
        }
        int resultado = (respuesta->codigo_operacion == MEMORIA_OK) ? 0 : -1;
        paquete_destroy(respuesta);
        pthread_mutex_unlock(&stick->mutex_fd);

        if (resultado != 0) return -1;

        bytes_escritos += a_escribir;      // Avanza el contador
    }

    return 0;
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
    list_destroy_and_destroy_elements(proceso->contexto_ejecucion->tabla_segmentos, (void*) destruir_segmento);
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
    t_memory_stick_alta* ms_alta = memory_stick_alta_create(stick->base, stick->tamanio, stick->puerto, stick->ip);
    t_paquete* paquete = paquete_create(MEMORY_STICK_ALTA, memory_stick_alta_serializar(ms_alta));
    paquete_send(paquete, fd_cpu);
    paquete_destroy(paquete);
    memory_stick_alta_destroy(ms_alta);
}

void notificacion_baja_stick_a_cpu(t_memory_stick* stick, int fd_cpu) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, stick->id);
    t_paquete* paquete = paquete_create(MEMORY_STICK_BAJA, buffer);
    paquete_send(paquete, fd_cpu);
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
    if (fd_swap == -1) return NULL;

    pthread_mutex_lock(&mutex_fd_swap);

    t_leer_bloque_swap* pedido = leer_bloque_swap_create(numero_bloque);
    t_paquete* pkt = paquete_create(LEER_BLOQUE_SWAP, leer_bloque_swap_serializar(pedido));
    paquete_send(pkt, fd_swap);
    paquete_destroy(pkt);
    leer_bloque_swap_destroy(pedido);

    t_paquete* resp = paquete_recv(fd_swap);
    if (resp == NULL) {
        pthread_mutex_unlock(&mutex_fd_swap);
        log_error(logger, "SWAP se desconectó durante lectura del bloque %u", numero_bloque);
        // TODO: manejar desconexión de SWAP si la cátedra lo requiere
        return NULL;
    }

    t_respuesta_swap* r = respuesta_swap_deserializar(resp->buffer);
    paquete_destroy(resp);
    pthread_mutex_unlock(&mutex_fd_swap);

    if (r == NULL || !r->exitoso || r->datos == NULL) {
        respuesta_swap_destroy(r);
        return NULL;
    }

    void* datos = malloc(r->tamanio);
    memcpy(datos, r->datos, r->tamanio);
    respuesta_swap_destroy(r);
    return datos;
}

// Devuelve 0 si ok, -1 si falla.
// datos debe tener exactamente swap_block_size bytes (con padding si hace falta).
int escribir_bloque_en_swap(uint32_t numero_bloque, void* datos) {
    if (fd_swap == -1) return -1;

    pthread_mutex_lock(&mutex_fd_swap);

    t_escribir_bloque_swap* pedido = escribir_bloque_swap_create(numero_bloque, swap_block_size, datos);
    t_paquete* pkt = paquete_create(ESCRIBIR_BLOQUE_SWAP, escribir_bloque_swap_serializar(pedido));
    paquete_send(pkt, fd_swap);
    paquete_destroy(pkt);
    escribir_bloque_swap_destroy(pedido);

    t_paquete* resp = paquete_recv(fd_swap);
    if (resp == NULL) {
        pthread_mutex_unlock(&mutex_fd_swap);
        log_error(logger, "SWAP se desconectó durante escritura del bloque %u", numero_bloque);
        return -1;
    }

    t_respuesta_swap* r = respuesta_swap_deserializar(resp->buffer);
    paquete_destroy(resp);
    pthread_mutex_unlock(&mutex_fd_swap);

    int resultado = (r != NULL && r->exitoso) ? 0 : -1;
    respuesta_swap_destroy(r);
    return resultado;
}

int suspender_proceso(uint32_t pid) {
    if (fd_swap == -1) {
        log_error(logger, "No hay SWAP conectado — no se puede suspender PID %u", pid);
        return -1;
    }

    t_proceso* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) return -1;

    t_list* segmentos = proceso->contexto_ejecucion->tabla_segmentos;

    // ---------- Chequeo previo: ¿entran TODOS los segmentos del proceso en SWAP? ----------
    uint32_t bloques_necesarios = 0;
    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* seg = list_get(segmentos, i);
        if (seg->suspendido) continue;                         // creo que no hace falta, no deberia haber un segmento suspendido del proceso que queremos suspender
        bloques_necesarios += (seg->limite + swap_block_size - 1) / swap_block_size;
    }
    if (bloques_necesarios == 0) return 0;  // Ya estaba suspendido

    pthread_mutex_lock(&mutex_swap_bloques);
    uint32_t libres = 0;
    for (uint32_t i = 0; i < swap_cant_bloques; i++) {
        if (swap_bloques_libres[i]){
            libres++;
        }
    } 
    pthread_mutex_unlock(&mutex_swap_bloques);

    if (libres < bloques_necesarios) {
        log_error(logger, "Sin espacio en SWAP para suspender PID %u (necesita %u, hay %u libres)", pid, bloques_necesarios, libres);
        return -1;  // No se toca nada, ningun segmento del proceso cambia de estado
    }

    // ---------- Ya garantizamos el espacio: mover segmento por segmento ----------
    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* seg = list_get(segmentos, i);
        if (seg->suspendido) continue;              // creo que no hace falta, no deberia haber un segmento suspendido del proceso que queremos suspender

        uint32_t num_bloques = (seg->limite + swap_block_size - 1) / swap_block_size;
        uint32_t* bloques = malloc(num_bloques * sizeof(uint32_t));
        for (uint32_t b = 0; b < num_bloques; b++) {
            bloques[b] = (uint32_t) asignar_bloque_swap();  // no puede dar -1: ya se garantizó espacio
        }
        void* datos = leer_de_stick(seg->base, seg->limite);
        if (datos == NULL) {
            // El stick se desconectó. desconectar_stick ya destruyó todos los procesos (incluido este), así que no hay nada más que deshacer.
            free(bloques);
            return -1;
        }

        void* bloque_buf = calloc(1, swap_block_size);
        for (uint32_t b = 0; b < num_bloques; b++) {
            uint32_t offset   = b * swap_block_size;
            uint32_t a_copiar = (offset + swap_block_size <= seg->limite)? swap_block_size : seg->limite - offset;
            memset(bloque_buf, 0, swap_block_size);
            memcpy(bloque_buf, (char*) datos + offset, a_copiar);
            escribir_bloque_en_swap(bloques[b], bloque_buf);  
        }
        free(bloque_buf);
        free(datos);

        seg->bloques_swap     = bloques;
        seg->num_bloques_swap = num_bloques;
        seg->base             = 0;
        seg->suspendido       = true;

        log_info(logger, "## Segmento %u del PID %u suspendido a SWAP (%u bloques)", seg->id, pid, num_bloques);
    }
    return 0;
}

int dessuspender_proceso(uint32_t pid) {
    if (fd_swap == -1) {
        log_error(logger, "No hay SWAP conectado — no se puede des-suspender PID %u", pid);
        return -1;
    }

    t_proceso* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) return -1;

    t_list* segmentos = proceso->contexto_ejecucion->tabla_segmentos;

    // ---------- FASE 1: reservar huecos para TODOS los segmentos suspendidos ----------
    t_list* reservados = list_create();

    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* seg = list_get(segmentos, i);
        if (!seg->suspendido) continue;

        uint32_t base_encontrada;
        if (!buscar_hueco_para_tamanio(seg->limite, &base_encontrada)) {
            // Rollback: nadie copió un byte todavía, solo deshacemos metadata
            for (int j = 0; j < list_size(reservados); j++) {
                t_segmento* r = list_get(reservados, j);
                r->base       = 0;
                r->suspendido = true;
            }
            list_destroy(reservados);
            log_error(logger, "Sin espacio en sticks para des-suspender PID %u (segmento %u)", pid, seg->id);
            return -1;
        }

        seg->base       = base_encontrada;
        seg->suspendido = false;  // "reservado": el hueco le pertenece, pero sin datos reales todavía
        list_add(reservados, seg);
    }

    // ---------- FASE 2: copiar los datos reales de SWAP a los huecos ya reservados ----------
    for (int i = 0; i < list_size(reservados); i++) {
        t_segmento* seg = list_get(reservados, i);

        void* bloque_buf = malloc(swap_block_size);
        for (uint32_t b = 0; b < seg->num_bloques_swap; b++) {
            void* leido = leer_bloque_de_swap(seg->bloques_swap[b]);
            if (leido == NULL) {
                free(bloque_buf);
                list_destroy(reservados);
                return -1;  // SWAP desconectado — caso ya aceptado fuera de alcance
            }

            uint32_t offset     = b * swap_block_size;
            uint32_t a_escribir = (offset + swap_block_size <= seg->limite) ? swap_block_size : seg->limite - offset;
            memcpy(bloque_buf, leido, a_escribir);
            free(leido);

            if (escribir_en_stick(seg->base + offset, a_escribir, bloque_buf) != 0) {
                free(bloque_buf);
                list_destroy(reservados);
                return -1;  // stick desconectado → desconectar_stick ya destruyó todo
            }
        }
        free(bloque_buf);

        for (uint32_t b = 0; b < seg->num_bloques_swap; b++) {
            liberar_bloque_swap(seg->bloques_swap[b]);
        }
        free(seg->bloques_swap);
        seg->bloques_swap     = NULL;
        seg->num_bloques_swap = 0;

        log_info(logger, "## Segmento %u del PID %u restaurado de SWAP a base %u", seg->id, pid, seg->base);
    }

    list_destroy(reservados);
    return 0;
}
