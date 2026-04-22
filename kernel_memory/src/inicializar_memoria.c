#include "../include/inicializar_memoria.h"

void inicializar_memoria()
{
    inicializar_configs();
    inicializar_logs();
    // imprimir_config();
    //inicializar_estructuras_memoria();
    iniciar_servidor_memoria();
    // inicializarMemoriaUsuario();
    // inicializarParticiones();   
    
}

void inicializar_logs() {
    memoria_logger = log_create("kernel_memory.log", "KERNEL_MEMORY", true, log_level);
    if (memoria_logger == NULL) {
        perror("Error al crear el logger");
        exit(EXIT_FAILURE);
    }
}

void inicializar_configs() {
    kernel_memory_config = config_create("kernel_memory.config");
    if (kernel_memory_config == NULL) {
        perror("Error al crear el config");
        exit(EXIT_FAILURE);
    }
    puerto_escucha      = config_get_string_value(kernel_memory_config, "PUERTO_ESCUCHA");
    segment_max_size    = config_get_int_value   (kernel_memory_config, "SEGMENT_MAX_SIZE");
    allocation_strategy = config_get_string_value(kernel_memory_config, "ALLOCATION_STRATEGY");
    instruction_delay   = config_get_int_value   (kernel_memory_config, "INSTRUCTION_DELAY");
    compaction_delay    = config_get_int_value   (kernel_memory_config, "COMPACTION_DELAY");
    scripts_basepath    = config_get_string_value(kernel_memory_config, "SCRIPTS_BASEPATH");
    log_level           = log_level_from_string(config_get_string_value(kernel_memory_config, "LOG_LEVEL"));
}

// void inicializar_estructuras_memoria() {
//     lista_cpus   = list_create();
//     lista_sticks = list_create();
//     pthread_mutex_init(&mutex_cpus,   NULL);
//     pthread_mutex_init(&mutex_sticks, NULL);
// }

void iniciar_servidor_memoria() {
    fd_escucha = iniciar_servidor(puerto_escucha, memoria_logger, "KERNEL_MEMORY");
    if (fd_escucha == -1) {
        log_error(memoria_logger, "Error al iniciar servidor en puerto %s", puerto_escucha);
        exit(EXIT_FAILURE);
    }
    log_debug(memoria_logger, "Servidor escuchando en puerto %s", puerto_escucha);
}

void atender_conexiones_memoria() {
    // Primero esperamos obligatoriamente al Scheduler
    int fd_scheduler = esperar_cliente(fd_escucha, memoria_logger);
    op_code handshake = recibir_operacion(fd_scheduler);

    if (handshake != HANDSHAKE_SCHEDULER) {
        log_error(memoria_logger, "La primera conexión no es del Scheduler. Cerrando.");
        close(fd_scheduler);
        exit(EXIT_FAILURE);
    }

    int respuesta_ok = HANDSHAKE_OK;
    send(fd_scheduler, &respuesta_ok, sizeof(int32_t), 0);

    log_info(memoria_logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_scheduler);

    // Luego aceptamos CPUs y Memory Sticks en loop
    while (1) {
        int fd_cliente = esperar_cliente(fd_escucha, memoria_logger);
        if (fd_cliente < 0) continue;

        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = fd_cliente;
        pthread_t hilo;
        pthread_create(&hilo, NULL, atender_nuevo_cliente, fd_ptr);
        pthread_detach(hilo);
    }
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
//     //destruir_memoria_sistema(memoria_sistema);
//     config_destroy(kernel_memory_config);
//     log_destroy(memoria_logger);
// }
