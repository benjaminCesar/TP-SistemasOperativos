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
    } else if (!list_is_empty(huecos)) {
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

bool buscar_hueco_para_tamanio_sin_compactar(uint32_t tamanio, uint32_t* base_encontrada) {
    t_list* segmentos_ordenados = obtener_segmentos_ordenados();
    t_list* huecos = calcular_huecos(segmentos_ordenados);
    list_destroy(segmentos_ordenados);

    t_hueco* hueco = seleccionar_hueco(huecos, tamanio);
    bool encontrado = hueco != NULL;
    if (encontrado) *base_encontrada = hueco->base;

    list_destroy_and_destroy_elements(huecos, free);
    return encontrado;
}

bool buscar_hueco_para_tamanio(uint32_t tamanio, uint32_t* base_encontrada) {
    if (base_encontrada == NULL || tamanio == 0 || espacio_libre_total() < tamanio)
        return false;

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
    pthread_mutex_lock(&mutex_fd_kernel_scheduler);
    paquete_send(paquete, fd_kernel_scheduler);
    pthread_mutex_unlock(&mutex_fd_kernel_scheduler);
    paquete_destroy(paquete);

    // Esperamos confirmación del Scheduler
    t_paquete* respuesta = paquete_recv(fd_kernel_scheduler);
    if (respuesta == NULL || respuesta->codigo_operacion != INICIAR_COMPACTACION) {
        log_error(logger, "Error en protocolo de compactación");
        if (respuesta != NULL) paquete_destroy(respuesta);
        return;
    }
    paquete_destroy(respuesta);

    /* Compactamos en orden ascendente de base. Mover hacia direcciones
     * menores en ese orden evita pisar el origen de un segmento que todavía
     * no fue copiado. obtener_segmentos_ordenados() excluye los segmentos
     * suspendidos, que no ocupan memoria principal y tienen sus bytes en
     * SWAP. */
    t_list* segmentos_ordenados = obtener_segmentos_ordenados();
    uint32_t cursor = 0;
    for (int i = 0; i < list_size(segmentos_ordenados); i++) {
        t_segmento* seg = list_get(segmentos_ordenados, i);
        if (seg->base != cursor) {
            mover_segmento(seg->base, cursor, seg->limite);
            seg->base = cursor;
        }
        cursor += seg->limite;
    }
    list_destroy(segmentos_ordenados);

    // Aplicamos delay
    usleep(config_km.compaction_delay * 1000);

    // Notificamos al Scheduler que terminó
    buffer = buffer_create(0);
    paquete = paquete_create(COMPACTACION_HECHA, buffer);
    pthread_mutex_lock(&mutex_fd_kernel_scheduler);
    paquete_send(paquete, fd_kernel_scheduler);
    pthread_mutex_unlock(&mutex_fd_kernel_scheduler);
    paquete_destroy(paquete);
    log_info(logger, "## Fin de compactación");
}

void mover_segmento(uint32_t base_origen, uint32_t base_destino, uint32_t tamanio) {
    if (base_origen == base_destino || tamanio == 0) return;
    void* datos = leer_de_stick(base_origen, tamanio);
    if (datos == NULL) {
        log_error(logger, "No se pudo leer el segmento durante compactación");
        return;
    }
    if (escribir_en_stick(base_destino, tamanio, datos) != 0)
        log_error(logger, "No se pudo escribir el segmento durante compactación");
    free(datos);
}

//crear_segmento_en(pid, id, tam, base) → crea t_segmento y lo agrega a la tabla del proceso
int crear_segmento_en(uint32_t pid, uint32_t id_segmento, uint32_t tamanio, uint32_t base) {
    t_proceso* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL || tamanio == 0 ||
        tamanio > (uint32_t) config_km.segment_max_size ||
        (uint64_t) base + tamanio > tamanio_memoria_total) {
        log_error(logger, "## PID: %u - No se pudo crear segmento %u de tamaño %u",
                  pid, id_segmento, tamanio);
        return -1;
    }

    t_list* tabla = proceso->contexto_ejecucion->tabla_segmentos;
    for (int i = 0; i < list_size(tabla); i++) {
        t_segmento* existente = list_get(tabla, i);
        if (existente->id == id_segmento) {
            log_error(logger, "## PID: %u - Ya existe el segmento %u", pid, id_segmento);
            return -1;
        }
    }

    t_segmento* segmento = calloc(1, sizeof(t_segmento));
    if (segmento == NULL) return -1;
    segmento->id = id_segmento;
    segmento->base = base;
    segmento->limite = tamanio;
    list_add(tabla, segmento);

    log_info(logger, "## PID: %u - Segmento Creado %u - Tamaño: %u",
             pid, id_segmento, tamanio);
    return 0;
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
            destruir_segmento(segmento);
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
            if (seg->suspendido) {
                log_error(logger, "PID: %u - Segmento %u está suspendido", pid, num_segmento);
                return -1;
            }
            // Verificar que el acceso no excede el límite del segmento
            if ((uint64_t) desplazamiento + tamanio > seg->limite) {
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