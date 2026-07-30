#include "../include/globals.h"
#include <signal.h>

static void cargar_configuracion(char* path_config);
static void iniciar_logger_io();
static void conectarse_a_kernel_scheduler();
static void registrar_interfaz_io();
static void esperar_peticiones_kernel_scheduler();
static void procesar_peticion(t_paquete* paquete);
static void atender_sleep(t_paquete* paquete);
static void atender_stdin(t_paquete* paquete);
static void atender_stdout(t_paquete* paquete);
static void enviar_fin_io(uint32_t pid);
static void enviar_respuesta_stdin(uint32_t pid, uint32_t cantidad, char* contenido);
static void finalizar_modulo();

int main(int argc, char* argv[]) {
    signal(SIGPIPE, SIG_IGN);
    if (argc < 3) {
        fprintf(stderr, "Uso: ./bin/io [Archivo Config] [Tipo]\n");
        return EXIT_FAILURE;
    }

    cargar_configuracion(argv[1]);

    tipo_io = io_tipo_from_string(argv[2]); 
    if (!io_tipo_es_valido(tipo_io)) {
        fprintf(stderr, "Tipo de IO invalido. Use STDIN, STDOUT o SLEEP\n");
        finalizar_modulo();
        return EXIT_FAILURE;
    }

    iniciar_logger_io();

    log_info(logger, "Modulo IO iniciado - Tipo: %s", io_tipo_to_string(tipo_io));

    conectarse_a_kernel_scheduler();
    registrar_interfaz_io();
    log_info(logger, "## Conectado a Kernel Scheduler");

    esperar_peticiones_kernel_scheduler();

    finalizar_modulo();
    return EXIT_SUCCESS;
}

static void cargar_configuracion(char* path_config) {
    config = config_create(path_config);
    if (config == NULL) {
        fprintf(stderr, "Error: no se encontro el archivo de configuracion en: %s\n", path_config);
        abort();
    }

    config_io.log_level = config_get_string_value(config, "LOG_LEVEL");
    config_io.ip_ks = config_get_string_value(config, "IP_KS");
    config_io.puerto_ks = config_get_string_value(config, "PUERTO_KS");
}

static void iniciar_logger_io() {
    char log_path[64];
    char log_name[64];

    snprintf(log_path, sizeof(log_path), "./io_%s.log", io_tipo_to_string(tipo_io));
    snprintf(log_name, sizeof(log_name), "IO %s", io_tipo_to_string(tipo_io));

    logger = log_create(log_path, log_name, 1, log_level_from_string(config_io.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente\n");
        finalizar_modulo();
        abort();
    }
}

static void conectarse_a_kernel_scheduler() {
    uint8_t respuesta = 0;

    do {
        ks_cliente = crear_conexion(config_io.ip_ks, config_io.puerto_ks, logger);
        if (ks_cliente < 0) usleep(250000);
    } while (ks_cliente < 0);

    t_handshake* handshake = handshake_create(IO);
    t_paquete* paquete = paquete_create(HANDSHAKE, handshake_serializar(handshake));

    int err = paquete_send(paquete, ks_cliente);
    handshake_destroy(handshake);
    paquete_destroy(paquete);

    if (err <= 0) {
        log_error(logger, "Error al enviar handshake a Kernel Scheduler");
        finalizar_modulo();
        abort();
    }

    err = recv(ks_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);
    if (err <= 0 || !respuesta) {
        log_error(logger, "Kernel Scheduler rechazo o no respondio el handshake");
        finalizar_modulo();
        abort();
    }
}

static void registrar_interfaz_io() {
    t_io_registro* registro = io_registro_create(tipo_io);
    t_paquete* paquete = paquete_create(REGISTRAR_IO, io_registro_serializar(registro));

    int enviados = paquete_send(paquete, ks_cliente);
    paquete_destroy(paquete);
    io_registro_destroy(registro);

    if (enviados <= 0) {
        log_error(logger, "No se pudo registrar la interfaz %s en Kernel Scheduler",
                  io_tipo_to_string(tipo_io));
        finalizar_modulo();
        abort();
    }
}

static void esperar_peticiones_kernel_scheduler() {
    log_info(logger, "Esperando peticiones de Kernel Scheduler...");

    while (1) {
        t_paquete* paquete = NULL;
        t_recv_status status = paquete_recv_con_status(ks_cliente, &paquete);

        if (status == RECV_DESCONEXION) {
            log_warning(logger, "Se desconecto Kernel Scheduler");
            break;
        }

        if (status == RECV_ERROR) {
            log_error(logger, "Error recibiendo paquete desde Kernel Scheduler");
            break;
        }

        procesar_peticion(paquete);
        paquete_destroy(paquete);
    }
}

static void procesar_peticion(t_paquete* paquete) {
    switch (paquete->codigo_operacion) {
        case IO_SLEEP_REQUEST:
            atender_sleep(paquete);
            break;
        case IO_STDIN_REQUEST:
            atender_stdin(paquete);
            break;
        case IO_STDOUT_REQUEST:
            atender_stdout(paquete);
            break;
        default:
            log_warning(logger, "Operacion desconocida recibida: %d", paquete->codigo_operacion);
            break;
    }
}

static void atender_sleep(t_paquete* paquete) {
    if (tipo_io != IO_TIPO_SLEEP) {
        log_warning(logger, "Se recibio IO_SLEEP_REQUEST pero este modulo es %s", io_tipo_to_string(tipo_io));
        return;
    }

    t_io_sleep* request = io_sleep_deserializar(paquete->buffer);

    log_info(logger, "## PID: %u - Inicio de IO", request->pid);
    log_info(logger, "## PID: %u - Haciendo sleep por %u milisegundos.", request->pid, request->tiempo_ms);

    usleep(request->tiempo_ms * 1000);

    log_info(logger, "## PID: %u - Fin de IO", request->pid);
    enviar_fin_io(request->pid);

    io_sleep_destroy(request);
}

static void atender_stdin(t_paquete* paquete) {
    if (tipo_io != IO_TIPO_STDIN) {
        log_warning(logger, "Se recibio IO_STDIN_REQUEST pero este modulo es %s", io_tipo_to_string(tipo_io));
        return;
    }

    t_io_stdin_request* request = io_stdin_request_deserializar(paquete->buffer);

    log_info(logger, "## PID: %u - Inicio de IO", request->pid);
    log_info(logger, "## PID: %u - Ingrese %u caracteres:", request->pid, request->cantidad);

    char* buffer = calloc((size_t) request->cantidad + 1, sizeof(char));
    if (buffer == NULL) {
        log_error(logger, "No se pudo reservar el buffer para STDIN del PID %u", request->pid);
        io_stdin_request_destroy(request);
        return;
    }

    char* linea = NULL;
    size_t tamanio_linea = 0;

    ssize_t leidos = getline(&linea, &tamanio_linea, stdin);
    if (leidos < 0) {
        log_warning(logger, "STDIN finalizó sin recibir entrada; se completará con \\0");
        free(linea);
        linea = calloc(1, 1);
        if (linea == NULL) {
            free(buffer);
            io_stdin_request_destroy(request);
            return;
        }
    } else {
        linea[strcspn(linea, "\n")] = '\0';
    }

    uint32_t cantidad_a_copiar = (uint32_t) strlen(linea);
    if (cantidad_a_copiar > request->cantidad) {
        cantidad_a_copiar = request->cantidad;
    }

    memcpy(buffer, linea, cantidad_a_copiar);

    enviar_respuesta_stdin(request->pid, request->cantidad, buffer);

    log_info(logger, "## PID: %u - Fin de IO", request->pid);

    free(buffer);
    free(linea);
    io_stdin_request_destroy(request);
}

static void atender_stdout(t_paquete* paquete) {
    if (tipo_io != IO_TIPO_STDOUT) {
        log_warning(logger, "Se recibio IO_STDOUT_REQUEST pero este modulo es %s", io_tipo_to_string(tipo_io));
        return;
    }

    t_io_stdout_request* request = io_stdout_request_deserializar(paquete->buffer);

    log_info(logger, "## PID: %u - Inicio de IO", request->pid);
    printf("%s\n", request->contenido);
    log_info(logger, "## PID: %u - %s", request->pid, request->contenido);
    log_info(logger, "## PID: %u - Fin de IO", request->pid);

    enviar_fin_io(request->pid);

    io_stdout_request_destroy(request);
}

static void enviar_fin_io(uint32_t pid) {
    t_io_fin* fin = io_fin_create(pid);
    t_paquete* paquete = paquete_create(IO_FIN_RESPONSE, io_fin_serializar(fin));

    if (paquete_send(paquete, ks_cliente) <= 0) {
        log_error(logger, "No se pudo enviar fin de IO para PID %u", pid);
    }

    io_fin_destroy(fin);
    paquete_destroy(paquete);
}

static void enviar_respuesta_stdin(uint32_t pid, uint32_t cantidad, char* contenido) {
    t_io_stdin_response* response = io_stdin_response_create(pid, cantidad, contenido);
    t_paquete* paquete = paquete_create(IO_STDIN_RESPONSE, io_stdin_response_serializar(response));

    if (paquete_send(paquete, ks_cliente) <= 0) {
        log_error(logger, "No se pudo enviar respuesta STDIN para PID %u", pid);
    }

    io_stdin_response_destroy(response);
    paquete_destroy(paquete);
}

static void finalizar_modulo() {
    if (ks_cliente >= 0) {
        liberar_conexion(ks_cliente);
        ks_cliente = -1;
    }

    if (config != NULL) {
        config_destroy(config);
        config = NULL;
    }

    if (logger != NULL) {
        log_destroy(logger);
        logger = NULL;
    }
}