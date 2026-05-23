#include "../include/inicializar_memoria.h"

void inicializar_memoria(char* path_config)
{
    inicializar_configs(path_config);
    inicializar_logs();
    // imprimir_config();
    //inicializar_estructuras_memoria();
    iniciar_servidor_memoria();
    atender_conexiones_memoria();
    inicializar_listas_con_mutex();
    // inicializarMemoriaUsuario();
    // inicializarParticiones();  
    finalizar_modulo(); 
}

void inicializar_configs(char* path_config) {
    config = config_create(path_config);
    if (config == NULL) {
        perror("Error al crear el config");
        exit(EXIT_FAILURE);
    }
    config_km.log_level           = config_get_string_value(config, "LOG_LEVEL");
    config_km.segment_max_size    = config_get_int_value   (config, "SEGMENT_MAX_SIZE");
    config_km.allocation_strategy = config_get_string_value(config, "ALLOCATION_STRATEGY");
    config_km.instrucion_delay    = config_get_int_value   (config, "INSTRUCTION_DELAY");
    config_km.compaction_delay    = config_get_int_value   (config, "COMPACTION_DELAY");
    config_km.scripts_basepath    = config_get_string_value(config, "SCRIPTS_BASEPATH");
    config_km.puerto_escucha      = config_get_string_value(config, "PUERTO_ESCUCHA");
}

void inicializar_logs() {
    logger = log_create("kernel_memory.log", "KERNEL_MEMORY", true, log_level_from_string(config_km.log_level));
    if (logger == NULL) {
        perror("Error al crear el logger");
        exit(EXIT_FAILURE);
    }
}

// void inicializar_estructuras_memoria() { 
    
// }

void iniciar_servidor_memoria(){
    fd_escucha = iniciar_servidor(config_km.puerto_escucha, logger); 
    if (fd_escucha == -1) {
        log_error(logger, "Error al iniciar servidor en puerto %s", config_km.puerto_escucha);
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Servidor escuchando en puerto %s", config_km.puerto_escucha);
}

void atender_conexiones_memoria() {
    do {
        fd_escucha = iniciar_servidor(config_km.puerto_escucha, logger);
    } while (fd_escucha < 0);
    log_info(logger, "Esperando cliente");
    while (1) {
        int fd_cliente = esperar_cliente(fd_escucha, logger);
        if (fd_cliente < 0) continue;
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = fd_cliente;
        pthread_t hilo;
        pthread_create(&hilo, NULL, atender_nuevo_cliente, fd_ptr);
        pthread_detach(hilo);
    }
}

void inicializar_listas_con_mutex()
{
    lista_cpus = inicializarListaYSemaforo(); // Lista de t_cpu*
    lista_sticks = inicializarListaYSemaforo(); // Lista de t_sticks*
    lista_procesos = inicializarListaYSemaforo(); // Lista de procsos en memoria
}

void terminar_colas_con_mutex()
{
    destruirListaYSemaforo(lista_cpus);
    destruirListaYSemaforo(lista_sticks);
    destruirListaYSemaforo(lista_procesos);
}

// ─────────────────────────────────────────
// void inicializar_memoria_usuario() {
//     // Por ahora vacío — acá irá la inicialización
//     // de las estructuras de segmentación (Check 3)
// }


// void terminar_programa(){
//     liberar_conexion(fd_escucha);
//     liberar_conexion(fd_scheduler);
//     liberar_conexion(fd_cpu);
//     liberar_conexion(fd_memory_sticks);
//     destruir_memoria_sistema(memoria_sistema);
//     terminar_colas_con_mutex();
//     config_destroy(kernel_memory_config);
//     log_destroy(memoria_logger);
// }

void finalizar_modulo() {
    log_destroy(logger);
    config_destroy(config);
}