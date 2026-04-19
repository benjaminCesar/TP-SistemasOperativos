#include <../include/cpu.h>

t_config* config = NULL;
t_config_cpu valores_cpu;
t_log* logger = NULL;
int fd_kernel_memory = -1;
int fd_kernel_scheduler = -1;
int fd_memory_sticks = -1;

int main(int argc, char* argv[]) {
  int identificador = atoi(argv[2]);
  //cargar_configuracion(argv[1]);
  cargar_configuracion("./cpu.config");

    char log_path[20];
    char log_name[20];
    sprintf(log_path, "./cpu_%s.log", argv[1]);
    sprintf(log_name, "Modulo CPU N°%s", argv[1]);
    logger = iniciar_logger(log_path, log_name, valores_cpu.log_level);

  fd_kernel_memory = crear_conexion("127.0.0.1", "9001", logger, "KERNEL_MEMORY");
  //enviar_handshake(fd_kernel_memory, identificador, logger);
  fd_kernel_scheduler = crear_conexion("127.0.0.1", "9002", logger, "KERNEL_SCHEDULER");
  //enviar_handshake(fd_kernel_scheduler, identificador, logger);
  fd_memory_sticks = crear_conexion("127.0.0.1", "9003", logger, "KERNEL_STICKS");
  int mensaje = 2;
  send(fd_memory_sticks, &mensaje, sizeof(mensaje), 0);
  //enviar_handshake(fd_memory_sticks, identificador, logger);



}

void cargar_configuracion(char* path) {
    config = config_create(path);

    if (config == NULL) {
        perror("Archivo de configuracion de cpu no encontrado \n");
        abort();
    }

    valores_cpu.log_level = config_get_string_value(config, "LOG_LEVEL");   
}