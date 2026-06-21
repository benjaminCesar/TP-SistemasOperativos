#include <../include/estructuras_memoria.h>

//espacio_libre_total() -> tamanio_memoria_total - suma de limites de todos los segmentos
uint32_t espacio_libre_total() {
    uint32_t ocupado = 0;
    pthread_mutex_lock(&lista_procesos->mutex);
    for (int i = 0; i < list_size(lista_procesos->lista); i++) {
        t_proceso* proceso = list_get(lista_procesos->lista, i);
        t_list* tabla = proceso->contexto_ejecucion->tabla_segmentos;
        for (int j = 0; j < list_size(tabla); j++) {
            t_segmento* seg = list_get(tabla, j);
            if (seg->suspendido) continue;          // Si el segmento está en swap, no ocupa memoria física
            ocupado += seg->limite;
        }
    }
    pthread_mutex_unlock(&lista_procesos->mutex);
    return tamanio_memoria_total - ocupado;
}

//obtener_segmentos_ordenados() → lista de t_segmento* de todos los procesos, ordenados por base
t_list* obtener_segmentos_ordenados() {
    t_list* segmentos = list_create();
    
    pthread_mutex_lock(&lista_procesos->mutex);
    for (int i = 0; i < list_size(lista_procesos->lista); i++) {
        t_proceso* proceso = list_get(lista_procesos->lista, i);
        t_list* tabla = proceso->contexto_ejecucion->tabla_segmentos;
        for (int j = 0; j < list_size(tabla); j++) {
            t_segmento* seg = list_get(tabla, j);
            if (seg->suspendido) continue;  // no ocupa memoria física
            list_add(segmentos, seg);
        }
    }
    pthread_mutex_unlock(&lista_procesos->mutex);

    list_sort(segmentos, (void*) comparar_por_base);
    
    return segmentos;
}

bool comparar_por_base(t_segmento* a, t_segmento* b) {
    return a->base < b->base;
}

//calcular_huecos(segmentos) → lista de t_hueco* con los espacios libres entre segmentos
t_list* calcular_huecos(t_list* segmentos) {
    t_list* huecos = list_create();
    uint32_t cursor = 0;

    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* seg = list_get(segmentos, i); 
        if (seg->base > cursor) {
            t_hueco* hueco = malloc(sizeof(t_hueco));
            hueco->base    = cursor;
            hueco->tamanio = seg->base - cursor;
            list_add(huecos, hueco);
        }
        cursor = seg->base + seg->limite;
    }

    // Hueco final hasta el fin de la memoria
    if (cursor < tamanio_memoria_total) {
        t_hueco* hueco = malloc(sizeof(t_hueco));
        hueco->base    = cursor;
        hueco->tamanio = tamanio_memoria_total - cursor;
        list_add(huecos, hueco);
    }

    return huecos;
}

//seleccionar_hueco(huecos, tam)  → Best Fit o Worst Fit según ALLOCATION_STRATEGY del config
t_hueco* seleccionar_hueco(t_list* huecos, uint32_t tamanio) {
    if (strcmp(config_km.allocation_strategy, "BEST") == 0) {
        list_sort(huecos, (void*) comparar_por_tamanio_asc);
        for (int i = 0; i < list_size(huecos); i++) {
            t_hueco* hueco = list_get(huecos, i);
            if (hueco->tamanio >= tamanio)
                return hueco;
        }
    } else {
        list_sort(huecos, (void*) comparar_por_tamanio_desc);
        t_hueco* hueco = list_get(huecos, 0);
        if (hueco != NULL && hueco->tamanio >= tamanio)
            return hueco;
    }

    return NULL;
}

bool comparar_por_tamanio_asc(t_hueco* a, t_hueco* b) {
    return a->tamanio < b->tamanio;
}

bool comparar_por_tamanio_desc(t_hueco* a, t_hueco* b) {
    return a->tamanio > b->tamanio;
}

// ALTERNATIVA B
// t_hueco* seleccionar_hueco(t_list* huecos, uint32_t tamanio) {
//     t_hueco* elegido = NULL;

//     for (int i = 0; i < list_size(huecos); i++) {
//         t_hueco* hueco = list_get(huecos, i);

//         if (hueco->tamanio < tamanio) continue; // no entra, saltear

//         if (elegido == NULL) {
//             elegido = hueco;
//             continue;
//         }

//         if (strcmp(config_km.allocation_strategy, "BEST") == 0) {
//             // Best Fit: quedarse con el más chico suficiente
//             if (hueco->tamanio < elegido->tamanio)
//                 elegido = hueco;
//         } else {
//             // Worst Fit: quedarse con el más grande
//             if (hueco->tamanio > elegido->tamanio)
//                 elegido = hueco;
//         }
//     }

//     return elegido; // NULL si ningún hueco es suficiente
// }

bool buscar_hueco_para_tamanio(uint32_t tamanio, uint32_t* base_encontrada) {

    // Hay espacio total suficiente
    t_list* segmentos_ordenados = obtener_segmentos_ordenados();
    t_list* huecos = calcular_huecos(segmentos_ordenados);
    list_destroy(segmentos_ordenados);
    t_hueco* hueco = seleccionar_hueco(huecos, tamanio); // Best o Worst Fit

    // Hay espacio pero no contiguo → compactar
    if (hueco == NULL) {
        list_destroy_and_destroy_elements(huecos, free); // No hay nada que usar, libero 
        compactar();
        // Recalcular despues de compactar
        segmentos_ordenados = obtener_segmentos_ordenados();
        huecos = calcular_huecos(segmentos_ordenados);
        list_destroy(segmentos_ordenados);               // No destruir elementos
        hueco = seleccionar_hueco(huecos, tamanio);
    }

    bool encontrado = (hueco != NULL);
    if (encontrado) {
        *base_encontrada = hueco->base;
    }
    list_destroy_and_destroy_elements(huecos, free);    // Después de usar hueco->base se destruye la lista que lo contiene
    return encontrado;
}

//compactar -> en caso de haber espacio en memoria pero no ser este contiguo
void compactar() {
    // Notificamos al Scheduler que necesitamos compactar
    log_info(logger, "## Inicio de compactación");
    t_buffer* buffer = buffer_create(0);
    t_paquete* paquete = paquete_create(COMPACTAR, buffer);
    paquete_send(paquete, fd_kernel_scheduler);
    paquete_destroy(paquete);

    // Esperamos confirmación del Scheduler
    t_paquete* respuesta = paquete_recv(fd_kernel_scheduler);
    if (respuesta->codigo_operacion != INICIAR_COMPACTACION) {
        log_error(logger, "Error en protocolo de compactación");
        paquete_destroy(respuesta);
        return;
    }
    paquete_destroy(respuesta);

    // Compactamos — movemos todos los segmentos al principio
    pthread_mutex_lock(&lista_procesos->mutex);
    uint32_t cursor = 0;
    for (int i = 0; i < list_size(lista_procesos->lista); i++) {
        t_proceso* proceso = list_get(lista_procesos->lista, i);
        t_list* tabla = proceso->contexto_ejecucion->tabla_segmentos;
        for (int j = 0; j < list_size(tabla); j++) {
            t_segmento* seg = list_get(tabla, j);
            // Mover el segmento en los sticks
            if (seg->base != cursor) {
                mover_segmento(seg->base, cursor, seg->limite);
                seg->base = cursor;
            }
            cursor += seg->limite;
        }
    }
    pthread_mutex_unlock(&lista_procesos->mutex);

    // Aplicamos delay
    usleep(config_km.compaction_delay * 1000);

    // Notificamos al Scheduler que terminó
    buffer = buffer_create(0);
    paquete = paquete_create(COMPACTACION_HECHA, buffer);
    paquete_send(paquete, fd_kernel_scheduler);
    paquete_destroy(paquete);
    log_info(logger, "## Fin de compactación");
}

void mover_segmento(uint32_t base_origen, uint32_t base_destino, uint32_t tamanio) {
    void* datos = leer_de_stick(base_origen, tamanio);
    escribir_en_stick(base_destino, tamanio, datos);
    free(datos);
}

//crear_segmento_en(pid, id, tam, base) → crea t_segmento y lo agrega a la tabla del proceso
void crear_segmento_en(uint32_t pid, uint32_t id_segmento, uint32_t tamanio, uint32_t base) {
    t_proceso* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) {
        log_error(logger, "## PID: %u - No se encontró el proceso para crear segmento", pid);
        return;
    }

    t_segmento* segmento = malloc(sizeof(t_segmento));
    segmento->id     = id_segmento;
    segmento->base   = base;
    segmento->limite = tamanio;
    segmento->suspendido       = false;
    segmento->bloques_swap     = NULL;
    segmento->num_bloques_swap = 0;

    list_add(proceso->contexto_ejecucion->tabla_segmentos, segmento);

    log_info(logger, "## PID: %u - Segmento Creado %u - Tamaño: %u", pid, id_segmento, tamanio);
}

int eliminar_segmento(uint32_t pid, uint32_t id_segmento) {
    t_proceso* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) {
        log_error(logger, "PID: %u - No se encontró el proceso", pid);
        return -1;
    }

    t_list* tabla = proceso->contexto_ejecucion->tabla_segmentos;
    for (int i = 0; i < list_size(tabla); i++) {
        t_segmento* segmento = list_get(tabla, i);
        if (segmento->id == id_segmento) {
            list_remove(tabla, i);
            // Si estaba en SWAP, liberar cada bloque del bitmap antes de hacer free
            if (segmento->suspendido) {
                for (uint32_t b = 0; b < segmento->num_bloques_swap; b++) {
                    liberar_bloque_swap(segmento->bloques_swap[b]);
                }
            }
            free(segmento->bloques_swap);
            free(segmento);
            log_info(logger, "## PID: %u - Segmento Eliminado %u ", pid, id_segmento);
            return 0;
        }
    }

    log_error(logger, "PID: %u - No se encontró el segmento %u", pid, id_segmento);
    return -1;
}

int mmu_traducir(uint32_t pid, uint32_t dir_logica, uint32_t tamanio, uint32_t* dir_fisica) {
    uint32_t num_segmento   = dir_logica / config_km.segment_max_size;
    uint32_t desplazamiento = dir_logica % config_km.segment_max_size;

    t_proceso* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) {
        log_error(logger, "PID: %u - Proceso no encontrado", pid);
        return -1;
    }

    t_list* tabla = proceso->contexto_ejecucion->tabla_segmentos;
    for (int i = 0; i < list_size(tabla); i++) {
        t_segmento* seg = list_get(tabla, i);
        if (seg->id == num_segmento) {
            // Verificar que el acceso no excede el límite del segmento
            if (desplazamiento + tamanio > seg->limite) {
                log_error(logger, "PID: %u - Segmentation Fault", pid);
                return -2; // SEG_FAULT
            }
            *dir_fisica = seg->base + desplazamiento;
            return 0;
        }
    }

    log_error(logger, "PID: %u - Segmento %u no encontrado", pid, num_segmento);
    return -1;
}