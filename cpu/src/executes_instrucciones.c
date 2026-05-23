#include "../include/executes_instrucciones.h"

// “## PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>”.

t_resultado_execute* execute_noop(t_instruccion* instruccion) {
    log_info(logger, "PID: %d - Ejecutando: NOOP", instruccion->pid);
    // No hace nada, solo consume el ciclo de CPU
    return resultado_execute_create(RES_CONTINUAR, false);
}
    
t_resultado_execute* execute_set(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    char* str_valor = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %d - Ejecutando: SET - Registro:%s, Valor:%s", instruccion->pid, registro, str_valor);
    
    uint32_t valor = atoi(str_valor);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    contexto_escribir_registro(cpu_estado->contexto_pendiente, registro, valor);
    pthread_mutex_unlock(&cpu_estado->mutex);

    return resultado_execute_create(RES_CONTINUAR, false);
}

t_resultado_execute* execute_mov_in(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %d - Ejecutando: MOV IN - Registro Datos:%s", instruccion->pid, registro);

    pthread_mutex_lock(&cpu_estado->mutex);
    // uint32_t direccion_logica = contexto_leer_registro(cpu_estado->contexto_pendiente, "SI");
    pthread_mutex_unlock(&cpu_estado->mutex);
    
    // TODO traducir direccion
    // buscar en MS correspondiente a esa direccion y leer el dato
    uint32_t dato_leido = 0;

    pthread_mutex_lock(&cpu_estado->mutex);
    contexto_escribir_registro(cpu_estado->contexto_pendiente, registro, dato_leido);
    pthread_mutex_unlock(&cpu_estado->mutex);

    return resultado_execute_create(RES_CONTINUAR, false); // TODO cuando hagamos lo de traducir direccion hay que verificar que el tipo_resultado puede ser RES_SEG_FAULT
}

t_resultado_execute* execute_mov_out(t_instruccion* instruccion) {
    char* registro = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %d - Ejecutando: MOV OUT - Registro Datos:%s", instruccion->pid, registro);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    // uint32_t direccion_logica = contexto_leer_registro(cpu_estado->contexto_pendiente, "DI");
    // uint32_t dato_a_escribir = contexto_leer_registro(cpu_estado->contexto_pendiente, registro);
    pthread_mutex_unlock(&cpu_estado->mutex);

    // TODO traducir direccion
    // buscar en MS correspondiente a esa direccion y escribir el dato

    return resultado_execute_create(RES_CONTINUAR, false); // TODO cuando hagamos lo de traducir direccion hay que verificar que el tipo_resultado puede ser RES_SEG_FAULT
}

t_resultado_execute* execute_sum(t_instruccion* instruccion) {
    char* reg_destino = list_get(instruccion->argumentos, 0);
    char* reg_origen = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %d - Ejecutando: SUM - Registro Destino:%s, Registro Origen:%s", instruccion->pid, reg_destino, reg_origen);
    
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
    log_info(logger, "PID: %d - Ejecutando: SUB - Registro Destino:%s, Registro Origen:%s", instruccion->pid, reg_destino, reg_origen);
    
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
    log_info(logger, "PID: %d - Ejecutando: JNZ - Registro:%s, Instruccion:%d", instruccion->pid, registro, instruccion_a_saltar);
    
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
    log_info(logger, "PID: %d - Ejecutando: COPY MEM - Registro Tamanio:%s", instruccion->pid, registro);
    
    pthread_mutex_lock(&cpu_estado->mutex);
    // uint32_t direccion_logica_a_leer     = contexto_leer_registro(cpu_estado->contexto_pendiente, "SI");
    // uint32_t bytes_a_leer                = contexto_leer_registro(cpu_estado->contexto_pendiente, registro);
    // uint32_t direccion_logica_a_escribir = contexto_leer_registro(cpu_estado->contexto_pendiente, "DI");
    pthread_mutex_unlock(&cpu_estado->mutex);

    // TODO traducir direcciones
    // buscar en MS correspondiente a la direccion_logica_a_leer y leer la cantidad de bytes indicadas por bytes_a_leer
    // escribir esos bytes en la MS correspondiente a la direccion_logica_a_escribir

    return resultado_execute_create(RES_CONTINUAR, false); // TODO cuando hagamos lo de traducir direccion hay que verificar que el tipo_resultado puede ser RES_SEG_FAULT
}

/* --- SYSCALLS --- */

t_resultado_execute* execute_mutex_create(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %d - Ejecutando: MUTEX CREATE - Nombre Mutex:%s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mutex_lock(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %d - Ejecutando: MUTEX LOCK - Nombre Mutex:%s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mutex_unlock(t_instruccion* instruccion) {
    char* nombre_mutex = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %d - Ejecutando: MUTEX UNLOCK - Nombre Mutex:%s", instruccion->pid, nombre_mutex);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mem_alloc(t_instruccion* instruccion) {
    char* id_segmento = list_get(instruccion->argumentos, 0);
    char* tamanio = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %d - Ejecutando: MEM ALLOC - Id del Segmento:%s, Tamanio:%s", instruccion->pid, id_segmento, tamanio);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_mem_free(t_instruccion* instruccion) {
    char* id_segmento = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %d - Ejecutando: MEM FREE - Id del Segmento:%s", instruccion->pid, id_segmento);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_sleep(t_instruccion* instruccion) {
    char* tiempo = list_get(instruccion->argumentos, 0);
    log_info(logger, "PID: %d - Ejecutando: SLEEP - Tiempo:%s", instruccion->pid, tiempo);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_stdout(t_instruccion* instruccion) {
    char* direccion_logica = list_get(instruccion->argumentos, 0);
    char* tamanio = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %d - Ejecutando: STDOUT - Registro Direccion Logica:%s, Registro Tamanio:%s", instruccion->pid, direccion_logica, tamanio);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_stdin(t_instruccion* instruccion) {
    char* direccion_logica = list_get(instruccion->argumentos, 0);
    char* tamanio = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %d - Ejecutando: STDIN - Registro Direccion Logica:%s, Registro Tamanio:%s", instruccion->pid, direccion_logica, tamanio);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_init_proc(t_instruccion* instruccion) {
    char* archivo_instrucciones = list_get(instruccion->argumentos, 0);
    char* prioridad = list_get(instruccion->argumentos, 1);
    log_info(logger, "PID: %d - Ejecutando: INIT PROC - Archivo de instrucciones:%s, Prioridad:%s", instruccion->pid, archivo_instrucciones, prioridad);
    
    return resultado_execute_create(RES_SYSCALL, false);
}

t_resultado_execute* execute_exit(t_instruccion* instruccion) {
    log_info(logger, "PID: %d - Ejecutando: EXIT", instruccion->pid);
    
    return resultado_execute_create(RES_SYSCALL, false);
}
