#include "../include/executes_instrucciones.h"

// “## PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>”.

t_resultado_execute* execute_noop(t_instruccion* instruccion) {
    log_info(logger, "PID: %u - Ejecutando: NOOP", instruccion->pid);
    // No hace nada, solo consume el ciclo de CPU
    return resultado_execute_create(RES_CONTINUAR, false);
}
    
t_resultado_execute* execute_set(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    char* str_valor = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %u - Ejecutando: SET - Registro:%s, Valor:%s", instruccion->pid, registro, str_valor);
    
    uint32_t valor = atoi(str_valor);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    contexto_escribir_registro(cpu_estado->contexto_pendiente, registro, valor);
    pthread_mutex_unlock(&cpu_estado->mutex);

    return resultado_execute_create(RES_CONTINUAR, false);
}

t_resultado_execute* execute_mov_in(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %u - Ejecutando: MOV IN - Registro Datos:%s", instruccion->pid, registro);

    pthread_mutex_lock(&cpu_estado->mutex);
    uint32_t direccion_logica = contexto_leer_registro(cpu_estado->contexto_pendiente, "SI");
    uint32_t tamanio_a_leer = contexto_tamanio_registro(cpu_estado->contexto_pendiente, registro);
    
    // traducir direccion
    traducir_direccion_result* resultado_traduccion = traducir_direccion_logica(direccion_logica, tamanio_a_leer);
    
    // retornar en caso de seg_fault
    if (resultado_traduccion->tipo == RES_SEG_FAULT) {
        log_warning(logger, "PID: %u - SEG_FAULT en MOV IN - Direccion Logica: %d", instruccion->pid, direccion_logica);
        traducir_direccion_result_destroy(resultado_traduccion);
        pthread_mutex_unlock(&cpu_estado->mutex);
        return resultado_execute_create(RES_SEG_FAULT, false);
    }

    uint32_t direccion_fisica = resultado_traduccion->direccion_fisica;
    traducir_direccion_result_destroy(resultado_traduccion);

    // buscar en los MS correspondientes a esa direccion y leer el dato
    uint32_t dato_leido = leer_en_ms(instruccion->pid,direccion_fisica, tamanio_a_leer);

    contexto_escribir_registro(cpu_estado->contexto_pendiente, registro, dato_leido);
    pthread_mutex_unlock(&cpu_estado->mutex);

    return resultado_execute_create(RES_CONTINUAR, false);
}

t_resultado_execute* execute_mov_out(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %u - Ejecutando: MOV OUT - Registro Datos:%s", instruccion->pid, registro);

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

    // buscar en los MS correspondientes a esa direccion y escribir el dato
    escribir_en_ms(instruccion->pid, direccion_fisica, dato_a_escribir, tamanio_a_escribir);
    
    return resultado_execute_create(RES_CONTINUAR, false);
    
}

t_resultado_execute* execute_sum(t_instruccion* instruccion) {
    char* reg_destino = list_get(instruccion->argumentos, 0);
    char* reg_origen = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %u - Ejecutando: SUM - Registro Destino:%s, Registro Origen:%s", instruccion->pid, reg_destino, reg_origen);
    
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
    log_info(logger, "PID: %u - Ejecutando: SUB - Registro Destino:%s, Registro Origen:%s", instruccion->pid, reg_destino, reg_origen);
    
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
    log_info(logger, "PID: %u - Ejecutando: JNZ - Registro:%s, Instruccion:%d", instruccion->pid, registro, instruccion_a_saltar);
    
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
    log_info(logger, "PID: %u - Ejecutando: COPY MEM - Registro Tamanio:%s", instruccion->pid, registro);
    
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

    // buscar en MS correspondiente a la direccion_logica_a_leer y leer la cantidad de bytes indicadas por bytes_a_copiar
    uint32_t dato_leido = leer_en_ms(instruccion->pid, direccion_fisica_leer, bytes_a_copiar);
    // escribir esos bytes en la MS correspondiente a la direccion_logica_a_escribir
    escribir_en_ms(instruccion->pid, direccion_fisica_escribir, dato_leido, bytes_a_copiar);

    return resultado_execute_create(RES_CONTINUAR, false);
}

/* --- SYSCALLS --- */

t_resultado_execute* execute_mutex_create(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %u - Ejecutando: MUTEX CREATE - Nombre Mutex:%s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mutex_lock(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %u - Ejecutando: MUTEX LOCK - Nombre Mutex:%s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mutex_unlock(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %u - Ejecutando: MUTEX UNLOCK - Nombre Mutex:%s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mem_alloc(t_instruccion* instruccion) {
    char* id_segmento = list_get(instruccion->argumentos, 0);
    char* tamanio = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %u - Ejecutando: MEM ALLOC - Id del Segmento:%s, Tamanio:%s", instruccion->pid, id_segmento, tamanio);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mem_free(t_instruccion* instruccion) {
    char* id_segmento = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %u - Ejecutando: MEM FREE - Id del Segmento:%s", instruccion->pid, id_segmento);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_sleep(t_instruccion* instruccion) {
    char* tiempo = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %u - Ejecutando: SLEEP - Tiempo:%s", instruccion->pid, tiempo);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_stdout(t_instruccion* instruccion) {
    char* direccion_logica_registro = list_get(instruccion->argumentos, 0);
    char* tamanio_registro = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %u - Ejecutando: STDOUT - Registro Direccion Logica:%s, Registro Tamanio:%s", instruccion->pid, direccion_logica_registro, tamanio_registro);
    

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

    uint32_t direccion_fisica = traduccion->direccion_fisica;
    traducir_direccion_result_destroy(traduccion);

    return resultado_execute_create_sobrecarga(RES_SYSCALL, false, direccion_fisica, tamanio);
}

t_resultado_execute* execute_stdin(t_instruccion* instruccion) {
    char* direccion_logica_registro = list_get(instruccion->argumentos, 0);
    char* tamanio_registro = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %u - Ejecutando: STDIN - Registro Direccion Logica:%s, Registro Tamanio:%s", instruccion->pid, direccion_logica_registro, tamanio_registro);
    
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

    uint32_t direccion_fisica = traduccion->direccion_fisica;
    traducir_direccion_result_destroy(traduccion);

    return resultado_execute_create_sobrecarga(RES_SYSCALL, false, direccion_fisica, tamanio);
}

t_resultado_execute* execute_init_proc(t_instruccion* instruccion) {
    char* archivo_instrucciones = list_get(instruccion->argumentos, 0);
    char* prioridad = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %u - Ejecutando: INIT PROC - Archivo de instrucciones:%s, Prioridad:%s", instruccion->pid, archivo_instrucciones, prioridad);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_exit(t_instruccion* instruccion) {
    log_info(logger, "PID: %u - Ejecutando: EXIT", instruccion->pid);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

// EXTRAS (Lecturas y Escrituras)

uint32_t leer_en_ms(uint32_t pid, uint32_t direccion_fisica, uint32_t tamanio_a_leer) {
    char* dato_leido = malloc(tamanio_a_leer);
    uint32_t offset = 0;

    // pedir la lectura al memory stick de los bytes direccionFisica + tamanio_a_leer
    // si direccionFisica + tamanio_a_leer supera el tamaño del memory stick, pedir la lectura hasta el limite del memory stick y luego pedir el resto al/a los memory stick siguiente
    do {
        // Buscar memory_stick correspondiente a esa direccion_fisica
        pthread_mutex_lock(&mutex_memory_sticks);
        t_memory_stick_entry* ms_entry = memory_stick_entry_find_by_direccion_fisica(memory_sticks, direccion_fisica);
        uint32_t ms_entry_base = ms_entry->base;
        uint32_t ms_entry_size = ms_entry->size;
        int ms_entry_socket = ms_entry->socket_fd;
        pthread_mutex_unlock(&mutex_memory_sticks);
        
        // Recalcular bytes para que el ms entienda, ya que ms arranca en byte 0
        uint32_t offset_en_ms = direccion_fisica - ms_entry_base;
        uint32_t bytes_a_leer_en_ms = MIN(ms_entry_size - offset_en_ms, tamanio_a_leer);
        
        // Enviamos la solicitud de lectura al memory stick
        ms_request_read* request = request_read_create(offset_en_ms, bytes_a_leer_en_ms);
        t_buffer* buffer_request = request_read_serializar(request);
        t_paquete* paquete_request = paquete_create (MS_REQUEST_LECTURA, buffer_request);
        paquete_send(paquete_request, ms_entry_socket);
        paquete_destroy(paquete_request);
        request_read_destroy(request);

        // Esperamos la respuesta del memory stick con el dato leído
        t_paquete* paquete_response = paquete_recv(ms_entry_socket);
        if (paquete_response->codigo_operacion != MS_RESPONSE_LECTURA) {
            // TODO manejar error de respuesta inesperada del memory stick
            log_error(logger, "PID: %u - Error al recibir respuesta de lectura del Memory Stick. Codigo de operacion recibido: %d", pid, paquete_response->codigo_operacion);
            paquete_destroy(paquete_response);
            continue; // Volvemos a intentar la lectura del memory stick
        }
        ms_response_read* response = response_read_deserializar(paquete_response->buffer);
        if (response->tamanio_leido != bytes_a_leer_en_ms) log_warning(logger, "PID: %u - Inconsistencia en bytes leidos: %u != %u", pid, request->tamanio_a_leer_local, bytes_a_leer_en_ms);
        memcpy(dato_leido + offset, response->datos_leidos, bytes_a_leer_en_ms);
        paquete_destroy(paquete_response);
        response_read_destroy(response);

        log_debug(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %s", pid, direccion_fisica, dato_leido);
        offset           += bytes_a_leer_en_ms;
        tamanio_a_leer   -= bytes_a_leer_en_ms;
        direccion_fisica += bytes_a_leer_en_ms;        
    } while (tamanio_a_leer > 0);

    uint32_t valor = 0;
    memcpy(&valor, dato_leido, tamanio_a_leer);
    
    log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %u", pid, direccion_fisica, valor);

    free(dato_leido);
    return valor;
}

void escribir_en_ms(uint32_t pid, uint32_t direccion_fisica, uint32_t dato_a_escribir, uint32_t tamanio_a_escribir) {
    char* dato_serializado = malloc(tamanio_a_escribir);
    memcpy(dato_serializado, &dato_a_escribir, tamanio_a_escribir);
    log_debug(logger, "PID: %u - Acción: Escribir - Dato serializado: %s", pid, dato_serializado);
    uint32_t offset = 0;

    // pedir la escritura al memory stick de los bytes direccionFisica + tamanio_a_escribir
    // si direccionFisica + tamanio_a_escribir supera el tamaño del memory stick, pedir la escritura hasta el limite del memory stick y luego pedir el resto al/a los memory stick siguiente
    do {
        // Buscar memory_stick correspondiente a esa direccion_fisica
        pthread_mutex_lock(&mutex_memory_sticks);
        t_memory_stick_entry* ms_entry = memory_stick_entry_find_by_direccion_fisica(memory_sticks, direccion_fisica);
        uint32_t ms_entry_base = ms_entry->base;
        uint32_t ms_entry_size = ms_entry->size;
        int ms_entry_socket = ms_entry->socket_fd;
        pthread_mutex_unlock(&mutex_memory_sticks);

        uint32_t offset_en_ms = direccion_fisica - ms_entry_base;
        uint32_t bytes_a_escribir_en_ms = MIN(ms_entry_size - offset_en_ms, tamanio_a_escribir);
        char* dato_a_escribir_en_ms = malloc(bytes_a_escribir_en_ms);
        memcpy(dato_a_escribir_en_ms, dato_serializado + offset, bytes_a_escribir_en_ms);
        log_debug(logger, "PID: %u - Acción: Escribir - Dato a escribir en MS: %s", pid, dato_a_escribir_en_ms);

        // Enviamos la solicitud de escritura al memory stick correspondiente a esa dirección física
        ms_request_write* request = request_write_create(offset_en_ms, bytes_a_escribir_en_ms, dato_a_escribir_en_ms);
        t_buffer* buffer_request = request_write_serializar(request);
        t_paquete* paquete_request = paquete_create(MS_REQUEST_ESCRITURA, buffer_request);
        paquete_send(paquete_request, ms_entry_socket);
        paquete_destroy(paquete_request);
        request_write_destroy(request);
        free(dato_a_escribir_en_ms);

        // Esperamos la respuesta del memory stick confirmando que se escribió el dato
        t_paquete* paquete_response = paquete_recv(ms_entry_socket);
        if (paquete_response->codigo_operacion != MS_RESPONSE_ESCRITURA) {
            log_error(logger, "PID: %u - Error al recibir respuesta de escritura del MS. Codigo: %d", pid, paquete_response->codigo_operacion);
            paquete_destroy(paquete_response);
            continue; // Volvemos a intentar escribir en el memory stick
        }
        ms_response_write* response = response_write_deserializar(paquete_response->buffer);
        if (response->resultado != 0) {
            log_error(logger, "PID: %u - Error al escribir en el MS. El MS respondió con resultado: %d", pid, response->resultado);
            response_write_destroy(response);
            continue; // Volvemos a intentar escribir en el memory stick
        }
        paquete_destroy(paquete_response);
        response_write_destroy(response);
        
        log_debug(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %s", pid, direccion_fisica, dato_serializado + offset);
        offset             += bytes_a_escribir_en_ms;
        tamanio_a_escribir -= bytes_a_escribir_en_ms;
        direccion_fisica   += bytes_a_escribir_en_ms;

    } while (tamanio_a_escribir > 0);

    log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u", pid, direccion_fisica, dato_a_escribir);

    free(dato_serializado);
}