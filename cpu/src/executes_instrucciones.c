#include "../include/executes_instrucciones.h"

// “## PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>”.

t_resultado_execute* execute_noop(t_instruccion* instruccion) {
    log_info(logger, "## PID: %u - Ejecutando: NOOP", instruccion->pid);
    // No hace nada, solo consume el ciclo de CPU
    return resultado_execute_create(RES_CONTINUAR, false);
}
    
t_resultado_execute* execute_set(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    char* str_valor = list_get(instruccion->argumentos, 1);
    log_info(logger, "## PID: %u - Ejecutando: SET - %s %s", instruccion->pid, registro, str_valor);
    
    uint32_t valor = atoi(str_valor);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    contexto_escribir_registro(cpu_estado->contexto_pendiente, registro, valor);
    pthread_mutex_unlock(&cpu_estado->mutex);

    return resultado_execute_create(RES_CONTINUAR, false);
}

t_resultado_execute* execute_mov_in(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    log_info(logger, "## PID: %u - Ejecutando: MOV_IN - %s", instruccion->pid, registro);

    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t direccion_logica = contexto_leer_registro(cpu_estado->contexto_pendiente, "SI");
    uint32_t tamanio_a_leer = contexto_tamanio_registro(cpu_estado->contexto_pendiente, registro);
    traducir_direccion_result* resultado_traduccion =
        traducir_direccion_logica(direccion_logica, tamanio_a_leer);
    pthread_mutex_unlock(&cpu_estado->mutex);

    if (resultado_traduccion == NULL || resultado_traduccion->tipo == RES_SEG_FAULT) {
        log_warning(logger, "PID: %u - SEG_FAULT en MOV IN - Direccion Logica: %u",
                    instruccion->pid, direccion_logica);
        traducir_direccion_result_destroy(resultado_traduccion);
        return resultado_execute_create(RES_SEG_FAULT, false);
    }

    uint32_t direccion_fisica = resultado_traduccion->direccion_fisica;
    traducir_direccion_result_destroy(resultado_traduccion);

    uint32_t dato_leido = 0;
    if (!leer_bytes_en_ms(instruccion->pid, direccion_fisica,
                          &dato_leido, tamanio_a_leer)) {
        return resultado_execute_create(RES_SEG_FAULT, false);
    }

    pthread_mutex_lock(&cpu_estado->mutex);
    contexto_escribir_registro(cpu_estado->contexto_pendiente, registro, dato_leido);
    pthread_mutex_unlock(&cpu_estado->mutex);

    return resultado_execute_create(RES_CONTINUAR, false);
}

t_resultado_execute* execute_mov_out(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    log_info(logger, "## PID: %u - Ejecutando: MOV_OUT - %s", instruccion->pid, registro);

    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t direccion_logica   = contexto_leer_registro(cpu_estado->contexto_pendiente, "DI");
    uint32_t dato_a_escribir    = contexto_leer_registro(cpu_estado->contexto_pendiente, registro);
    uint32_t tamanio_a_escribir = contexto_tamanio_registro(cpu_estado->contexto_pendiente, registro);

    // traducir direccion
    traducir_direccion_result* traduccion = traducir_direccion_logica(direccion_logica, tamanio_a_escribir);
    pthread_mutex_unlock(&cpu_estado->mutex);

    // retornar en caso de seg_fault
    if (traduccion->tipo == RES_SEG_FAULT) {
        log_warning(logger, "PID: %u - SEG_FAULT en MOV OUT - Direccion Logica: %d", instruccion->pid, direccion_logica);
        traducir_direccion_result_destroy(traduccion);
        return resultado_execute_create(RES_SEG_FAULT, false);
    }

    uint32_t direccion_fisica = traduccion->direccion_fisica;
    traducir_direccion_result_destroy(traduccion);

    bool ok = escribir_en_ms(instruccion->pid, direccion_fisica,
                             dato_a_escribir, tamanio_a_escribir);
    return resultado_execute_create(ok ? RES_CONTINUAR : RES_SEG_FAULT, false);
    
}

t_resultado_execute* execute_sum(t_instruccion* instruccion) {
    char* reg_destino = list_get(instruccion->argumentos, 0);
    char* reg_origen = list_get(instruccion->argumentos, 1);
    log_info(logger, "## PID: %u - Ejecutando: SUM - %s %s", instruccion->pid, reg_destino, reg_origen);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t valor_destino = contexto_leer_registro(cpu_estado->contexto_pendiente, reg_destino);
    uint32_t valor_origen = contexto_leer_registro(cpu_estado->contexto_pendiente, reg_origen);
    uint32_t resultado = valor_destino + valor_origen;
    contexto_escribir_registro(cpu_estado->contexto_pendiente, reg_destino, resultado);
    pthread_mutex_unlock(&cpu_estado->mutex);
    
    return resultado_execute_create(RES_CONTINUAR, false);
}

t_resultado_execute* execute_sub(t_instruccion* instruccion) {
    char* reg_destino = list_get(instruccion->argumentos, 0);
    char* reg_origen = list_get(instruccion->argumentos, 1);
    log_info(logger, "## PID: %u - Ejecutando: SUB - %s %s", instruccion->pid, reg_destino, reg_origen);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t valor_destino = contexto_leer_registro(cpu_estado->contexto_pendiente, reg_destino);
    uint32_t valor_origen = contexto_leer_registro(cpu_estado->contexto_pendiente, reg_origen);
    uint32_t resultado = valor_destino - valor_origen;
    contexto_escribir_registro(cpu_estado->contexto_pendiente, reg_destino, resultado);
    pthread_mutex_unlock(&cpu_estado->mutex);

    return resultado_execute_create(RES_CONTINUAR, false);
}

t_resultado_execute* execute_jnz(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    uint32_t instruccion_a_saltar = atoi(list_get(instruccion->argumentos, 1));
    log_info(logger, "## PID: %u - Ejecutando: JNZ - %s %u", instruccion->pid, registro, instruccion_a_saltar);
    
    bool modificado = false;
    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t valor_registro = contexto_leer_registro(cpu_estado->contexto_pendiente, registro);
    if (valor_registro != 0) {
        cpu_estado->contexto_pendiente->PC = instruccion_a_saltar;
        modificado = true; // El true indica que se modificó el PC, por lo que no se debe incrementar para la próxima instrucción
    }
    pthread_mutex_unlock(&cpu_estado->mutex);
    
    return resultado_execute_create(RES_CONTINUAR, modificado); 
}

t_resultado_execute* execute_copy_mem(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    log_info(logger, "## PID: %u - Ejecutando: COPY_MEM - %s", instruccion->pid, registro);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t direccion_logica_a_leer     = contexto_leer_registro(cpu_estado->contexto_pendiente, "SI");
    uint32_t bytes_a_copiar                = contexto_leer_registro(cpu_estado->contexto_pendiente, registro);
    uint32_t direccion_logica_a_escribir = contexto_leer_registro(cpu_estado->contexto_pendiente, "DI");
    
    // traducir direccion logica a leer
    traducir_direccion_result* traduccion_leer = traducir_direccion_logica(direccion_logica_a_leer, bytes_a_copiar);
    // traducir direccion logica a escribir
    traducir_direccion_result* traduccion_escribir = traducir_direccion_logica(direccion_logica_a_escribir, bytes_a_copiar);
    pthread_mutex_unlock(&cpu_estado->mutex);

    // retornar en caso de seg_fault
    if (traduccion_leer->tipo == RES_SEG_FAULT || traduccion_escribir->tipo == RES_SEG_FAULT) {
        log_warning(logger, "PID: %u - SEG_FAULT en COPY_MEM - Direccion Logica a Leer: %d, Direccion Logica a Escribir: %d", instruccion->pid, direccion_logica_a_leer, direccion_logica_a_escribir);
        traducir_direccion_result_destroy(traduccion_leer);
        traducir_direccion_result_destroy(traduccion_escribir);
        return resultado_execute_create(RES_SEG_FAULT, false);
    }

    uint32_t direccion_fisica_leer = traduccion_leer->direccion_fisica;
    uint32_t direccion_fisica_escribir = traduccion_escribir->direccion_fisica;
    traducir_direccion_result_destroy(traduccion_leer);
    traducir_direccion_result_destroy(traduccion_escribir);

    void* datos = bytes_a_copiar > 0 ? malloc(bytes_a_copiar) : NULL;
    if (bytes_a_copiar > 0 && datos == NULL) {
        log_error(logger, "PID: %u - Sin memoria para COPY_MEM", instruccion->pid);
        return resultado_execute_create(RES_SEG_FAULT, false);
    }

    bool ok = leer_bytes_en_ms(instruccion->pid, direccion_fisica_leer,
                               datos, bytes_a_copiar) &&
              escribir_bytes_en_ms(instruccion->pid, direccion_fisica_escribir,
                                    datos, bytes_a_copiar);
    free(datos);

    return resultado_execute_create(ok ? RES_CONTINUAR : RES_SEG_FAULT, false);
}

/* --- SYSCALLS --- */

t_resultado_execute* execute_mutex_create(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "## PID: %u - Ejecutando: MUTEX_CREATE - %s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mutex_lock(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "## PID: %u - Ejecutando: MUTEX_LOCK - %s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mutex_unlock(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "## PID: %u - Ejecutando: MUTEX_UNLOCK - %s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mem_alloc(t_instruccion* instruccion) {
    char* id_segmento = list_get(instruccion->argumentos, 0);
    char* tamanio = list_get(instruccion->argumentos, 1);
    log_info(logger, "## PID: %u - Ejecutando: MEM_ALLOC - %s %s", instruccion->pid, id_segmento, tamanio);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mem_free(t_instruccion* instruccion) {
    char* id_segmento = list_get(instruccion->argumentos, 0);
    log_info(logger, "## PID: %u - Ejecutando: MEM_FREE - %s", instruccion->pid, id_segmento);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_sleep(t_instruccion* instruccion) {
    char* tiempo = list_get(instruccion->argumentos, 0);
    log_info(logger, "## PID: %u - Ejecutando: SLEEP - %s", instruccion->pid, tiempo);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_stdout(t_instruccion* instruccion) {
    char* direccion_logica_registro = list_get(instruccion->argumentos, 0);
    char* tamanio_registro = list_get(instruccion->argumentos, 1);
    log_info(logger, "## PID: %u - Ejecutando: STDOUT - %s %s", instruccion->pid, direccion_logica_registro, tamanio_registro);
    

    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t direccion_logica = contexto_leer_registro(cpu_estado->contexto_pendiente, direccion_logica_registro);
    uint32_t tamanio          = contexto_leer_registro(cpu_estado->contexto_pendiente, tamanio_registro);
    
    // traducir direccion logica
    traducir_direccion_result* traduccion = traducir_direccion_logica(direccion_logica, tamanio);
    pthread_mutex_unlock(&cpu_estado->mutex);

    // retornar en caso de seg_fault
    if (traduccion->tipo == RES_SEG_FAULT) {
        log_warning(logger, "PID: %u - SEG_FAULT en STDOUT - Direccion Logica: %u", instruccion->pid, direccion_logica);
        traducir_direccion_result_destroy(traduccion);
        return resultado_execute_create(RES_SEG_FAULT, false);
    }

    /* La traducción se realiza para validar el acceso. La syscall conserva
     * la dirección lógica porque Kernel Memory es quien realiza la lectura
     * solicitada por el Scheduler. */
    traducir_direccion_result_destroy(traduccion);

    return resultado_execute_create_sobrecarga(
        RES_SYSCALL, false, direccion_logica, tamanio);
}

t_resultado_execute* execute_stdin(t_instruccion* instruccion) {
    char* direccion_logica_registro = list_get(instruccion->argumentos, 0);
    char* tamanio_registro = list_get(instruccion->argumentos, 1);
    log_info(logger, "## PID: %u - Ejecutando: STDIN - %s %s", instruccion->pid, direccion_logica_registro, tamanio_registro);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t direccion_logica = contexto_leer_registro(cpu_estado->contexto_pendiente, direccion_logica_registro);
    uint32_t tamanio          = contexto_leer_registro(cpu_estado->contexto_pendiente, tamanio_registro);
    
    // traducir direccion logica
    traducir_direccion_result* traduccion = traducir_direccion_logica(direccion_logica, tamanio);
    pthread_mutex_unlock(&cpu_estado->mutex);

    // retornar en caso de seg_fault
    if (traduccion->tipo == RES_SEG_FAULT) {
        log_warning(logger, "PID: %u - SEG_FAULT en STDIN - Direccion Logica: %u", instruccion->pid, direccion_logica);
        traducir_direccion_result_destroy(traduccion);
        return resultado_execute_create(RES_SEG_FAULT, false);
    }

    /* Igual que STDOUT: la CPU valida mediante la MMU, pero el Scheduler
     * debe enviar a Kernel Memory la dirección lógica original. */
    traducir_direccion_result_destroy(traduccion);

    return resultado_execute_create_sobrecarga(
        RES_SYSCALL, false, direccion_logica, tamanio);
}

t_resultado_execute* execute_init_proc(t_instruccion* instruccion) {
    char* archivo_instrucciones = list_get(instruccion->argumentos, 0);
    char* prioridad = list_get(instruccion->argumentos, 1);
    log_info(logger, "## PID: %u - Ejecutando: INIT_PROC - %s %s", instruccion->pid, archivo_instrucciones, prioridad);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_exit(t_instruccion* instruccion) {
    log_info(logger, "## PID: %u - Ejecutando: EXIT", instruccion->pid);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

// EXTRAS (Lecturas y Escrituras)

static char* valor_memoria_a_string(const void* datos, uint32_t tamanio) {
    if (tamanio <= sizeof(uint32_t)) {
        uint32_t valor = 0;
        memcpy(&valor, datos, tamanio);
        return string_from_format("%u", valor);
    }

    char* valor = string_new();
    string_append(&valor, "0x");
    const uint8_t* bytes = datos;
    for (uint32_t i = 0; i < tamanio; i++) {
        string_append_with_format(&valor, "%02X", bytes[i]);
    }
    return valor;
}

static t_memory_stick_entry* buscar_stick(uint32_t direccion_fisica) {
    pthread_mutex_lock(&mutex_memory_sticks);
    t_memory_stick_entry* entry =
        memory_stick_entry_find_by_direccion_fisica(memory_sticks, direccion_fisica);
    pthread_mutex_unlock(&mutex_memory_sticks);
    return entry;
}

bool leer_bytes_en_ms(uint32_t pid, uint32_t direccion_fisica,
                      void* destino, uint32_t tamanio) {
    if (tamanio == 0) return true;
    if (destino == NULL) return false;

    uint32_t direccion_inicial = direccion_fisica;
    uint32_t procesados = 0;

    while (procesados < tamanio) {
        t_memory_stick_entry* entry = buscar_stick(direccion_fisica);
        if (entry == NULL) {
            log_error(logger, "PID: %u - No existe Memory Stick para dirección física %u",
                      pid, direccion_fisica);
            return false;
        }

        uint32_t offset_local = direccion_fisica - entry->base;
        uint32_t disponibles = entry->size - offset_local;
        uint32_t cantidad = MIN(disponibles, tamanio - procesados);
        if (cantidad == 0) return false;

        ms_request_read* request = request_read_create(offset_local, cantidad);
        t_paquete* pedido = paquete_create(MS_REQUEST_LECTURA,
                                           request_read_serializar(request));
        request_read_destroy(request);

        pthread_mutex_lock(&entry->mutex_socket);
        int enviados = paquete_send(pedido, entry->socket_fd);
        paquete_destroy(pedido);
        t_paquete* respuesta = enviados > 0 ? paquete_recv(entry->socket_fd) : NULL;
        pthread_mutex_unlock(&entry->mutex_socket);

        if (respuesta == NULL || respuesta->codigo_operacion != MS_RESPONSE_LECTURA) {
            log_error(logger, "PID: %u - Falló lectura en Memory Stick", pid);
            paquete_destroy(respuesta);
            return false;
        }

        ms_response_read* payload = response_read_deserializar(respuesta->buffer);
        paquete_destroy(respuesta);
        if (payload == NULL || payload->tamanio_leido != cantidad) {
            log_error(logger, "PID: %u - Lectura incompleta en Memory Stick", pid);
            response_read_destroy(payload);
            return false;
        }

        memcpy((char*) destino + procesados, payload->datos_leidos, cantidad);
        response_read_destroy(payload);
        procesados += cantidad;
        direccion_fisica += cantidad;
    }

    char* valor_leido = valor_memoria_a_string(destino, tamanio);
    log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %s",
             pid, direccion_inicial, valor_leido);
    free(valor_leido);
    return true;
}

bool escribir_bytes_en_ms(uint32_t pid, uint32_t direccion_fisica,
                          const void* origen, uint32_t tamanio) {
    if (tamanio == 0) return true;
    if (origen == NULL) return false;

    uint32_t direccion_inicial = direccion_fisica;
    uint32_t procesados = 0;

    while (procesados < tamanio) {
        t_memory_stick_entry* entry = buscar_stick(direccion_fisica);
        if (entry == NULL) {
            log_error(logger, "PID: %u - No existe Memory Stick para dirección física %u",
                      pid, direccion_fisica);
            return false;
        }

        uint32_t offset_local = direccion_fisica - entry->base;
        uint32_t disponibles = entry->size - offset_local;
        uint32_t cantidad = MIN(disponibles, tamanio - procesados);
        if (cantidad == 0) return false;

        ms_request_write* request = request_write_create(
            offset_local, cantidad, (char*) origen + procesados);
        t_paquete* pedido = paquete_create(MS_REQUEST_ESCRITURA,
                                           request_write_serializar(request));
        request_write_destroy(request);

        pthread_mutex_lock(&entry->mutex_socket);
        int enviados = paquete_send(pedido, entry->socket_fd);
        paquete_destroy(pedido);
        t_paquete* respuesta = enviados > 0 ? paquete_recv(entry->socket_fd) : NULL;
        pthread_mutex_unlock(&entry->mutex_socket);

        if (respuesta == NULL || respuesta->codigo_operacion != MS_RESPONSE_ESCRITURA) {
            log_error(logger, "PID: %u - Falló escritura en Memory Stick", pid);
            paquete_destroy(respuesta);
            return false;
        }

        ms_response_write* payload = response_write_deserializar(respuesta->buffer);
        paquete_destroy(respuesta);
        if (payload == NULL || payload->resultado != 0) {
            log_error(logger, "PID: %u - Memory Stick rechazó escritura", pid);
            response_write_destroy(payload);
            return false;
        }
        response_write_destroy(payload);

        procesados += cantidad;
        direccion_fisica += cantidad;
    }

    char* valor_escrito = valor_memoria_a_string(origen, tamanio);
    log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %s",
             pid, direccion_inicial, valor_escrito);
    free(valor_escrito);
    return true;
}

uint32_t leer_en_ms(uint32_t pid, uint32_t direccion_fisica,
                    uint32_t tamanio_a_leer) {
    uint32_t valor = 0;
    if (tamanio_a_leer > sizeof(valor)) {
        log_error(logger, "PID: %u - Tamaño de registro inválido: %u",
                  pid, tamanio_a_leer);
        return 0;
    }
    if (!leer_bytes_en_ms(pid, direccion_fisica, &valor, tamanio_a_leer)) return 0;
    return valor;
}

bool escribir_en_ms(uint32_t pid, uint32_t direccion_fisica,
                    uint32_t dato_a_escribir, uint32_t tamanio_a_escribir) {
    if (tamanio_a_escribir > sizeof(dato_a_escribir)) {
        log_error(logger, "PID: %u - Tamaño de registro inválido: %u",
                  pid, tamanio_a_escribir);
        return false;
    }
    return escribir_bytes_en_ms(pid, direccion_fisica,
                                &dato_a_escribir, tamanio_a_escribir);
}
