//#include "../include/globals.h"
#include "../include/escuchar_ks.h"
#include "../include/escuchar_km.h"
#include "../include/ciclo_instruccion.h"
#include <signal.h>

void cargar_configuracion(char* path_config);
void iniciar_logger(void);
void conectarse_a_kernel_scheduler(void);
void conectarse_a_kernel_memory(void);
void solicitar_contexto_ejecucion(void);
void finalizar_modulo(void);

/*
MODULO: CPU
	SERVIDOR DE: -
	CLIENTE DE: KERNEL_SCHEDULER, KERNEL_MEMORY, MEMORY_STICKs
*/
int main(int argc, char* argv[]) {
    signal(SIGPIPE, SIG_IGN);
    if (argc != 3) {
        fprintf(stderr, "Uso: ./bin/cpu [Archivo Config] [Identificador]\n");
        return EXIT_FAILURE;
    }

    cpu_id = atoi(argv[2]);

    cargar_configuracion(argv[1]);
    iniciar_logger();
    memory_sticks = list_create();
    if (memory_sticks == NULL) {
        log_debug(logger, "Error al crear la lista de memory sticks");

        finalizar_modulo();
        abort();
    }
    // inicializamos el mutex de la lista de memory_sticks
    pthread_mutex_init(&mutex_memory_sticks, NULL);

    //conectar a kernel_scheduler
    conectarse_a_kernel_scheduler();
    log_debug(logger, "Conectado a Kernel Scheduler");
    t_buffer* registro_ks_buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(registro_ks_buffer, (uint32_t) cpu_id);
    t_paquete* registro_ks = paquete_create(REGISTRAR_CPU, registro_ks_buffer);
    int err = paquete_send(registro_ks, ks_cliente);
    paquete_destroy(registro_ks);
    if (err <= 0) {
        log_debug(logger, "Error al registrar CPU ID en KERNEL_SCHEDULER");

        finalizar_modulo();
        abort();
    }

    //conectar a kernel_memory
    conectarse_a_kernel_memory();
    log_debug(logger, "Conectado a Kernel Memory");
    t_buffer* registro_km_buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(registro_km_buffer, (uint32_t) cpu_id);
    t_paquete* registro_km = paquete_create(REGISTRAR_CPU, registro_km_buffer);
    err = paquete_send(registro_km, km_cliente);
    paquete_destroy(registro_km);
    if (err <= 0) {
        log_debug(logger, "Error al registrar CPU ID en KERNEL_MEMORY");

        finalizar_modulo();
        abort();
    }
    err = recv(km_cliente, &tam_max_segmento, sizeof(int), MSG_WAITALL);
    if (err <= 0) {
        log_debug(logger, "Error al recibir tamaño maximo de segmento desde KERNEL_MEMORY");

        finalizar_modulo();
        abort();
    }

    //Como reconocer los distintos memory sticks que se pueden ir conectando en medio de la ejecucion?? Y conectarse a ellos??
    // Ver para Checkpoint-3
    /*
    uint8_t ms_respuesta = 0;
    ms_cliente = crear_conexion(config_cpu.ip_ms, config_cpu.puerto_ms, logger);
    t_handshake* ms_handshake = handshake_create(CPU);
    t_paquete* ms_handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(ms_handshake));
    paquete_send(ms_handshake_paquete, ms_cliente);
    recv(ms_cliente, &ms_respuesta, sizeof(uint8_t), MSG_WAITALL);
    handshake_destroy(ms_handshake);
    paquete_destroy(ms_handshake_paquete);
    if(!ms_respuesta) {
        liberar_conexion(ks_cliente);
        liberar_conexion(km_cliente);
        liberar_conexion(ms_cliente);
        finalizar_modulo();
        abort();
    }
    */

    cpu_estado = estado_cpu_create();

    // Hilo de escucha de KERNEL_SCHEDULER
    pthread_t hilo_escucha_ks;
    pthread_create(&hilo_escucha_ks, NULL, escuchar_ks, NULL);
    pthread_detach(hilo_escucha_ks);

    // Hilo de escucha de KERNEL_MEMORY
    pthread_t hilo_escucha_km;
    pthread_create(&hilo_escucha_km, NULL, escuchar_km, NULL);
    pthread_detach(hilo_escucha_km);

    // Ciclo de vida del modulo CPU
    while(1) {
        sem_wait(&cpu_estado->sem_recepcion_pid);
        solicitar_contexto_ejecucion(); // paquete_send a km_cliente con el pid recibido de ks_cliente
        sem_wait(&cpu_estado->sem_recepcion_contexto);
        ciclo_instruccion();
    }

    finalizar_modulo();
    return 0;
}

void cargar_configuracion(char* path_config) {
    config = config_create(path_config);
    if (config == NULL) {
        fprintf(stderr, "Error: no se encontro el archivo de configuracion en: %s\n", path_config);
        abort();
    }

    config_cpu.log_level = config_get_string_value(config, "LOG_LEVEL");

    config_cpu.ip_km     = config_get_string_value(config, "IP_KM");
    config_cpu.puerto_km = config_get_string_value(config, "PUERTO_KM");
    config_cpu.ip_ks     = config_get_string_value(config, "IP_KS");
    config_cpu.puerto_ks = config_get_string_value(config, "PUERTO_KS");
}

void iniciar_logger() {
    char log_path[64];
    char log_name[64];
    sprintf(log_path, "./cpu_%d.log", cpu_id);
    sprintf(log_name, "CPU N°%d", cpu_id);
    logger = log_create(log_path, log_name, 1, log_level_from_string(config_cpu.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        config_destroy(config);
        abort();
    }
}

void conectarse_a_kernel_scheduler() {
    uint8_t respuesta = 0;

    log_debug(logger, "Aguardando que KERNEL_SCHEDULER inicie el servidor");
    do {
        ks_cliente = crear_conexion(config_cpu.ip_ks, config_cpu.puerto_ks, logger);
        if (ks_cliente < 0) usleep(200000);
    } while (ks_cliente < 0);

    t_handshake* ks_handshake = handshake_create(CPU);
    t_paquete* ks_handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(ks_handshake));

    int err = paquete_send(ks_handshake_paquete, ks_cliente);
    handshake_destroy(ks_handshake);
    paquete_destroy(ks_handshake_paquete);
    if (err <= 0) {
        log_debug(logger, "Error al enviar handshake a KERNEL_SCHEDULER");

        finalizar_modulo();
        abort();
    }

    err = recv(ks_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);
    if (err <= 0) {
        log_debug(logger, "Error al recibir respuesta del handshake con KERNEL_SCHEDULER");

        finalizar_modulo();
        abort();
    }
    if(!respuesta) {
        log_debug(logger, "KERNEL_SCHEDULER rechazo el handshake. Respuesta: %d", respuesta);

        finalizar_modulo();
        abort();
    }
}

void conectarse_a_kernel_memory() {
    uint8_t respuesta = 0;

    log_debug(logger, "Aguardando que KERNEL_MEMORY inicie el servidor");
    do {
        km_cliente = crear_conexion(config_cpu.ip_km, config_cpu.puerto_km, logger);
        if (km_cliente < 0) usleep(200000);
    } while (km_cliente < 0);

    t_handshake* km_handshake = handshake_create(CPU);
    t_paquete* km_handshake_paquete = paquete_create(HANDSHAKE, handshake_serializar(km_handshake));

    int err = paquete_send(km_handshake_paquete, km_cliente);
    handshake_destroy(km_handshake);
    paquete_destroy(km_handshake_paquete);
    if (err <= 0) {
        log_debug(logger, "Error al enviar handshake a KERNEL_MEMORY");

        finalizar_modulo();
        abort();
    }

    err = recv(km_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);
    if (err <= 0) {
        log_debug(logger, "Error al recibir respuesta del handshake con KERNEL_MEMORY");

        finalizar_modulo();
        abort();
    }
    if (!respuesta) {
        log_debug(logger, "KERNEL_MEMORY rechazo el handshake. Respuesta: %d", respuesta);

        finalizar_modulo();
        abort();
    }
}

void solicitar_contexto_ejecucion() {
    pthread_mutex_lock(&cpu_estado->mutex);
	t_peticion_contexto* contexto = peticion_contexto_create(cpu_estado->pid_actual);
    pthread_mutex_unlock(&cpu_estado->mutex);

	t_paquete* paquete = paquete_create(PETICION_CONTEXTO, peticion_contexto_serializar(contexto));
	paquete_send(paquete, km_cliente);
	paquete_destroy(paquete);
	peticion_contexto_destroy(contexto);
}

void finalizar_modulo() {
    if (cpu_estado != NULL) estado_cpu_destroy(cpu_estado);
    if (memory_sticks != NULL) list_destroy_and_destroy_elements(memory_sticks, memory_stick_entry_destroy); // memory_stick_entry_destroy libera la conexion con el memory_stick
    
    if (ks_cliente >= 0) liberar_conexion(ks_cliente);
    if (km_cliente >= 0) liberar_conexion(km_cliente);
    pthread_mutex_destroy(&mutex_memory_sticks);

    if (logger != NULL) log_destroy(logger);   
    if (config != NULL) config_destroy(config);
}
