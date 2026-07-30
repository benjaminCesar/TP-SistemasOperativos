#include "../include/main.h"
#include "../include/atencion_cpu.h"
#include "../include/atencion_io.h"
#include "../include/comunicacion_km.h"
#include "../include/planificacion_mediano.h"

#include <signal.h>
#include <stdlib.h>
#include <unistd.h>

static bool crear_proceso_inicial(void);
static void validar_configuracion(void);
static void manejar_senal(int numero_senal);

typedef struct {
    int fd;
} t_cliente_activo;

static t_list* clientes_activos = NULL;
static pthread_mutex_t mutex_clientes = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond_clientes = PTHREAD_COND_INITIALIZER;

static void registrar_cliente_activo(t_cliente_activo* cliente);
static void desregistrar_cliente_activo(t_cliente_activo* cliente);
static void cerrar_clientes_activos(void);
static void esperar_clientes_finalizados(void);

/*
    MODULO: KERNEL_SCHEDULER
        SERVIDOR DE: CPUs, IOs
        CLIENTE DE: KERNEL_MEMORY
*/
int main(int argc, char* argv[]) {
    signal(SIGPIPE, SIG_IGN);
    struct sigaction accion = {0};
    accion.sa_handler = manejar_senal;
    sigemptyset(&accion.sa_mask);
    sigaction(SIGINT, &accion, NULL);
    sigaction(SIGTERM, &accion, NULL);

    if (argc != 3) {
        fprintf(stderr, "Uso: ./bin/kernel_scheduler [Archivo Config] [Path Proceso Inicial]\n");
        return EXIT_FAILURE;
    }

    cargar_configuracion(argv[1]);
    validar_configuracion();

    logger = log_create("./kernel_scheduler.log", "KERNEL_SCHEDULER", 1,
                        log_level_from_string(config_ks.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inició el log correctamente\n");
        finalizar_modulo();
        return EXIT_FAILURE;
    }

    path_proceso_inicial = strdup(argv[2]);
    init_planificacion();
    pthread_mutex_lock(&mutex_clientes);
    clientes_activos = list_create();
    pthread_mutex_unlock(&mutex_clientes);

    conectarse_a_kernel_memory();
    if (!scheduler_activo || km_cliente < 0) {
        finalizar_modulo();
        return EXIT_FAILURE;
    }
    if (!iniciar_receptor_kernel_memory()) {
        log_error(logger, "No se pudo iniciar el receptor de Kernel Memory");
        finalizar_modulo();
        return EXIT_FAILURE;
    }
    if (!iniciar_planificador_mediano()) {
        log_error(logger, "No se pudo iniciar el planificador de mediano plazo");
        finalizar_modulo();
        return EXIT_FAILURE;
    }
    log_info(logger, "## Conectado a Kernel Memory");

    if (!crear_proceso_inicial()) {
        finalizar_modulo();
        return EXIT_FAILURE;
    }

    do {
        fd_escucha = iniciar_servidor(config_ks.puerto_escucha, logger);
        if (scheduler_activo && fd_escucha < 0) usleep(250000);
    } while (scheduler_activo && fd_escucha < 0);

    if (!scheduler_activo) {
        finalizar_modulo();
        return EXIT_FAILURE;
    }

    while (scheduler_activo) {
        int fd_cliente = esperar_cliente(fd_escucha, logger);
        if (fd_cliente < 0) continue;

        t_cliente_activo* cliente = malloc(sizeof(t_cliente_activo));
        cliente->fd = fd_cliente;
        registrar_cliente_activo(cliente);

        pthread_t thread;
        if (pthread_create(&thread, NULL, atender_cliente, cliente) != 0) {
            log_error(logger, "No se pudo crear el hilo para atender una conexión");
            desregistrar_cliente_activo(cliente);
            close(fd_cliente);
            free(cliente);
            continue;
        }
        pthread_detach(thread);
    }

    finalizar_modulo();
    return EXIT_SUCCESS;
}

void cargar_configuracion(char* path_config) {
    config = config_create(path_config);
    if (config == NULL) {
        fprintf(stderr, "Error: no se encontró el archivo de configuración en: %s\n", path_config);
        abort();
    }

    const char* requeridas[] = {
        "LOG_LEVEL", "PLANIFICATION_ALGORITHM", "RR_QUANTUM",
        "QUEUE_PREEMPTION", "SUSPENSION_TIMEOUT", "PUERTO_ESCUCHA",
        "IP_KM", "PUERTO_KM", NULL
    };
    for (int i = 0; requeridas[i] != NULL; i++) {
        if (!config_has_property(config, (char*) requeridas[i])) {
            fprintf(stderr, "Falta la propiedad obligatoria %s en %s\n",
                    requeridas[i], path_config);
            config_destroy(config);
            config = NULL;
            abort();
        }
    }

    config_ks.log_level = config_get_string_value(config, "LOG_LEVEL");
    config_ks.planification_algorithm = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    config_ks.queue_preemption = config_get_string_value(config, "QUEUE_PREEMPTION");
    config_ks.rr_quantum = config_get_int_value(config, "RR_QUANTUM");
    config_ks.suspension_timeout = config_get_int_value(config, "SUSPENSION_TIMEOUT");

    config_ks.puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    config_ks.ip_km = config_get_string_value(config, "IP_KM");
    config_ks.puerto_km = config_get_string_value(config, "PUERTO_KM");

    if (config_has_property(config, "QUEUES_ALGORITHMS")) {
        config_ks.queues_algorithms = config_get_array_value(config, "QUEUES_ALGORITHMS");
    } else {
        /* FIFO y RR no requieren QUEUES_ALGORITHMS según el enunciado.
         * Se conserva un array vacío para simplificar el cleanup existente. */
        config_ks.queues_algorithms = calloc(1, sizeof(char*));
    }
}

static void validar_configuracion(void) {
    if (!string_equals_ignore_case(config_ks.planification_algorithm, "FIFO") &&
        !string_equals_ignore_case(config_ks.planification_algorithm, "RR") &&
        !string_equals_ignore_case(config_ks.planification_algorithm, "CMN")) {
        fprintf(stderr, "PLANIFICATION_ALGORITHM inválido: %s\n",
                config_ks.planification_algorithm);
        abort();
    }

    if (config_ks.rr_quantum < 0 || config_ks.suspension_timeout < 0) {
        fprintf(stderr, "RR_QUANTUM y SUSPENSION_TIMEOUT no pueden ser negativos\n");
        abort();
    }

    if (!string_equals_ignore_case(config_ks.queue_preemption, "TRUE") &&
        !string_equals_ignore_case(config_ks.queue_preemption, "FALSE")) {
        fprintf(stderr, "QUEUE_PREEMPTION debe ser TRUE o FALSE\n");
        abort();
    }

    if (string_equals_ignore_case(config_ks.planification_algorithm, "CMN")) {
        int cantidad = cantidad_colas_multinivel();
        if (cantidad == 0) {
            fprintf(stderr, "CMN requiere al menos un algoritmo en QUEUES_ALGORITHMS\n");
            abort();
        }
        for (int i = 0; i < cantidad; i++) {
            if (!string_equals_ignore_case(config_ks.queues_algorithms[i], "FIFO") &&
                !string_equals_ignore_case(config_ks.queues_algorithms[i], "RR")) {
                fprintf(stderr, "QUEUES_ALGORITHMS[%d] inválido: %s\n",
                        i, config_ks.queues_algorithms[i]);
                abort();
            }
        }
    }

    bool requiere_quantum = string_equals_ignore_case(
        config_ks.planification_algorithm, "RR");
    if (string_equals_ignore_case(config_ks.planification_algorithm, "CMN")) {
        for (int i = 0; i < cantidad_colas_multinivel(); i++) {
            requiere_quantum |= string_equals_ignore_case(
                config_ks.queues_algorithms[i], "RR");
        }
    }
    if (requiere_quantum && config_ks.rr_quantum <= 0) {
        fprintf(stderr, "RR_QUANTUM debe ser mayor a cero cuando se utiliza RR\n");
        abort();
    }
}

void conectarse_a_kernel_memory(void) {
    uint8_t respuesta = 0;

    do {
        km_cliente = crear_conexion(config_ks.ip_km, config_ks.puerto_km, logger);
        if (scheduler_activo && km_cliente < 0) usleep(250000);
    } while (scheduler_activo && km_cliente < 0);

    if (!scheduler_activo || km_cliente < 0) return;

    t_handshake* handshake = handshake_create(KERNEL_SCHEDULER);
    t_paquete* paquete = paquete_create(HANDSHAKE, handshake_serializar(handshake));

    int enviados = paquete_send(paquete, km_cliente);
    paquete_destroy(paquete);
    handshake_destroy(handshake);

    if (enviados <= 0 ||
        recv(km_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL) <= 0 ||
        !respuesta) {
        if (scheduler_activo)
            log_error(logger, "No se pudo completar el handshake con Kernel Memory");
        liberar_conexion(km_cliente);
        km_cliente = -1;
        scheduler_activo = false;
    }
}

static bool crear_proceso_inicial(void) {
    /* Las prioridades del TP comienzan en 0. Por eso PID 0, que tiene
     * prioridad máxima, utiliza prioridad 0. */
    next_pid = 0;

    if (!memoria_iniciar_proceso(0, path_proceso_inicial)) {
        if (scheduler_activo)
            log_error(logger, "No se pudo crear el proceso inicial en Kernel Memory");
        return false;
    }

    t_process* inicial = crear_proceso_nuevo(0, -1, 0, p_CPU, path_proceso_inicial);
    encolar(NEW, inicial);
    log_info(logger, "## (0) Se crea el proceso - Estado: NEW");
    planificarLargoPlazo();
    return true;
}

void* atender_cliente(void* cliente_ptr) {
    t_cliente_activo* cliente = cliente_ptr;
    int fd_conexion = cliente->fd;

    t_paquete* paquete = paquete_recv(fd_conexion);
    if (paquete == NULL) goto finalizar_cliente;

    if (paquete->codigo_operacion != HANDSHAKE) {
        log_warning(logger, "Conexión rechazada: se esperaba HANDSHAKE y llegó %d",
                    paquete->codigo_operacion);
        paquete_destroy(paquete);
        goto finalizar_cliente;
    }

    t_handshake* handshake = handshake_deserializar(paquete->buffer);
    t_codigo_modulo modulo = handshake->codigo_modulo;
    handshake_destroy(handshake);
    paquete_destroy(paquete);

    switch (modulo) {
        case CPU:
            atender_cpu(fd_conexion);
            break;

        case IO:
            atender_io(fd_conexion);
            break;

        default: {
            uint8_t respuesta = 0;
            send(fd_conexion, &respuesta, sizeof(uint8_t), 0);
            break;
        }
    }

finalizar_cliente:
    close(fd_conexion);
    desregistrar_cliente_activo(cliente);
    free(cliente);
    return NULL;
}

void finalizar_modulo(void) {
    scheduler_activo = false;

    if (fd_escucha >= 0) {
        shutdown(fd_escucha, SHUT_RDWR);
        close(fd_escucha);
        fd_escucha = -1;
    }

    cerrar_clientes_activos();
    detener_receptor_kernel_memory();
    detener_planificador_mediano();
    detener_temporizadores_quantum();
    esperar_clientes_finalizados();

    pthread_mutex_lock(&mutex_clientes);
    if (clientes_activos != NULL) {
        list_destroy(clientes_activos);
        clientes_activos = NULL;
    }
    pthread_mutex_unlock(&mutex_clientes);
    if (km_cliente >= 0) {
        liberar_conexion(km_cliente);
        km_cliente = -1;
    }

    destruir_planificacion();

    free(path_proceso_inicial);
    path_proceso_inicial = NULL;

    if (config_ks.queues_algorithms != NULL) {
        string_array_destroy(config_ks.queues_algorithms);
        config_ks.queues_algorithms = NULL;
    }

    if (logger != NULL) {
        log_destroy(logger);
        logger = NULL;
    }
    if (config != NULL) {
        config_destroy(config);
        config = NULL;
    }
}

static void manejar_senal(int numero_senal) {
    (void) numero_senal;
    scheduler_activo = false;

    /* Desbloqueamos tanto accept() como cualquier operación síncrona que
     * esté esperando una respuesta de Kernel Memory. El hilo receptor de KM
     * propagará la desconexión a la condición correspondiente y permitirá
     * que el cierre ordenado continúe. */
    if (fd_escucha >= 0) shutdown(fd_escucha, SHUT_RDWR);
    if (km_cliente >= 0) shutdown(km_cliente, SHUT_RDWR);
}

static void registrar_cliente_activo(t_cliente_activo* cliente) {
    pthread_mutex_lock(&mutex_clientes);
    if (clientes_activos == NULL) clientes_activos = list_create();
    list_add(clientes_activos, cliente);
    pthread_mutex_unlock(&mutex_clientes);
}

static void desregistrar_cliente_activo(t_cliente_activo* cliente) {
    pthread_mutex_lock(&mutex_clientes);
    if (clientes_activos != NULL) list_remove_element(clientes_activos, cliente);
    pthread_cond_broadcast(&cond_clientes);
    pthread_mutex_unlock(&mutex_clientes);
}

static void cerrar_clientes_activos(void) {
    pthread_mutex_lock(&mutex_clientes);
    for (int i = 0; clientes_activos != NULL && i < list_size(clientes_activos); i++) {
        t_cliente_activo* cliente = list_get(clientes_activos, i);
        if (cliente->fd >= 0) shutdown(cliente->fd, SHUT_RDWR);
    }
    pthread_mutex_unlock(&mutex_clientes);
}

static void esperar_clientes_finalizados(void) {
    pthread_mutex_lock(&mutex_clientes);
    while (clientes_activos != NULL && list_size(clientes_activos) > 0)
        pthread_cond_wait(&cond_clientes, &mutex_clientes);
    pthread_mutex_unlock(&mutex_clientes);
}

