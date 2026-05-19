#include "../include/io.h"

t_log* logger = NULL;
int fd_kernel_scheduler = -1;
char* tipo_io = NULL;

int main(int argc, char* argv[]) {

    if (argc < 3) {
        printf("Uso: ./bin/io [Archivo Config] [Tipo]\n");
        return EXIT_FAILURE;
    }

    cargar_configuracion(argv[1]);

    tipo_io = argv[2];

    if (!tipo_io_valido(tipo_io)) {
        printf("Tipo de IO invalido. Use STDIN, STDOUT o SLEEP\n");
        destruir_configuracion();
        return EXIT_FAILURE;
    }

    char log_path[40];
    char log_name[40];

    sprintf(log_path, "./io_%s.log", tipo_io);
    sprintf(log_name, "Modulo IO %s", tipo_io);

    logger = iniciar_logger(log_path, log_name, valores_io.log_level);

    log_info(logger, "Modulo IO iniciado");
    log_info(logger, "Tipo de IO: %s", tipo_io);

    conectar_a_kernel_scheduler();

    enviar_handshake_io();

    esperar_peticiones_kernel();

    int conexiones[] = {fd_kernel_scheduler, -1};
    terminar_programa(conexiones, logger, io_config);

    return EXIT_SUCCESS;
}

bool tipo_io_valido(char* tipo) {
    return strcmp(tipo, "STDIN") == 0 ||
           strcmp(tipo, "STDOUT") == 0 ||
           strcmp(tipo, "SLEEP") == 0;
}

void conectar_a_kernel_scheduler() {
    fd_kernel_scheduler = crear_conexion(
        valores_io.ip_kernel,
        valores_io.puerto_kernel,
        logger,
        "KERNEL_SCHEDULER"
    );

    if (fd_kernel_scheduler == 0) {
        log_error(logger, "No se pudo conectar a Kernel Scheduler");
        destruir_configuracion();
        log_destroy(logger);
        exit(EXIT_FAILURE);
    }

    log_info(logger, "## Conectado a Kernel Scheduler");
}

void enviar_handshake_io() {
    int tamanio_tipo = strlen(tipo_io)+1;

    send(fd_kernel_scheduler,&tamanio_tipo,sizeof(int),0);
    send(fd_kernel_scheduler,tipo_io,tamanio_tipo,0);

    log_info(logger,"Handshake enviado a Kernel Scheduler - Tipo IO: %s", tipo_io);
}

void esperar_peticiones_kernel() {
    log_info(logger,"Esperando peticiones de Kernel Scheduler...");

    while (1) {
        int codigo_operacion;

        int bytes_recibidos = recv(
            fd_kernel_scheduler,
            &codigo_operacion,
            sizeof(int),
            MSG_WAITALL
        );

        if (bytes_recibidos <= 0) {
            log_error(logger, "Se desconecto Kernel Scheduler");
            break;
        }

        switch (codigo_operacion) {
            case IO_OP_SLEEP:
                atender_sleep();
                break;

            case IO_OP_STDIN:
                atender_stdin();
                break;

            case IO_OP_STDOUT:
                atender_stdout();
                break;

            default:
                log_warning(logger, "Operacion desconocida recibida: %d", codigo_operacion);
                break;
        }
    }
}

void atender_sleep() {
    int pid;
    int tiempo_ms;

    recv(fd_kernel_scheduler,&pid,sizeof(int),MSG_WAITALL);
    recv(fd_kernel_scheduler,&tiempo_ms,sizeof(int),MSG_WAITALL);

    log_info(logger,"## PID: %d - Inicio de IO", pid);
    log_info(logger,"## PID: %d - Haciendo sleep por %d milisegundos.",pid,tiempo_ms);

    usleep(tiempo_ms*1000);

    log_info(logger,"## PID: %d - Fin de IO",pid);

    enviar_fin_io(pid);
}

void atender_stdin() {
    int pid;
    int cantidad;

    recv(fd_kernel_scheduler,&pid,sizeof(int),MSG_WAITALL);
    recv(fd_kernel_scheduler,&cantidad, sizeof(int),MSG_WAITALL);

    log_info(logger,"## PID: %d - Inicio de IO",pid);
    log_info(logger,"## PID: %d - Ingrese %d caracteres:",pid,cantidad);

    char* buffer = calloc(cantidad,sizeof(char));
    char* linea = NULL;
    size_t tamanio_linea = 0;

    getline(&linea, &tamanio_linea, stdin);

    linea[strcspn(linea, "\n")] = '\0';

    int cantidad_a_copiar = strlen(linea);

    if (cantidad_a_copiar > cantidad) {
        cantidad_a_copiar = cantidad;
    }

    memcpy(buffer, linea, cantidad_a_copiar);

    //Respuesta al Kernel Scheduler: pid + cantidad + contenido leído.
    send(fd_kernel_scheduler,&pid,sizeof(int),0);
    send(fd_kernel_scheduler,&cantidad,sizeof(int),0);
    send(fd_kernel_scheduler,buffer,cantidad,0);

    log_info(logger, "## PID: %d - Fin de IO", pid);

    free(buffer);
    free(linea);
}

void atender_stdout() {
    int pid;
    int cantidad;

    recv(fd_kernel_scheduler,&pid,sizeof(int),MSG_WAITALL);
    recv(fd_kernel_scheduler,&cantidad,sizeof(int),MSG_WAITALL);

    char* contenido = calloc(cantidad + 1,sizeof(char));

    recv(fd_kernel_scheduler,contenido,cantidad,MSG_WAITALL);

    log_info(logger,"## PID: %d - Inicio de IO",pid);

    printf("%s\n", contenido);
    log_info(logger,"## PID: %d - %s", pid,contenido);

    log_info(logger,"## PID: %d - Fin de IO",pid);

    enviar_fin_io(pid);

    free(contenido);
}

void enviar_fin_io(int pid) {
    int codigo = IO_FIN;

    send(fd_kernel_scheduler,&codigo,sizeof(int),0);
    send(fd_kernel_scheduler,&pid,sizeof(int),0);
}