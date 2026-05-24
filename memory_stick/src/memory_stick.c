#include <../include/memory_stick.h>

t_config* config = NULL;
t_config_memory_stick valores_memory_stick;
t_log* logger = NULL;
int fd_kernel_memory = -1;
int fd_memory_stick = -1;
int fd_cpu = -1;

int main(int argc, char* argv[]) {
  
  //cargar_configuracion(argv[1]);
  cargar_configuracion("./memory_stick.config");
  int tamanio = atoi(argv[2]);

  logger = iniciar_logger("./memory_stick.log", "Memory Stick", valores_memory_stick.log_level);

  fd_kernel_memory = crear_conexion("127.0.0.1", "9001", logger, "KERNEL_MEMORY");
  //enviar_handshake(fd_kernel_memory, 0, logger);
  fd_memory_stick = iniciar_servidor("9003", logger, "MEMORY_STICK");
  fd_cpu = esperar_cliente(fd_memory_stick, logger);
  //recibir_handshake()
  int mensaje;
  recv(fd_cpu, &mensaje, sizeof(mensaje), MSG_WAITALL);
  log_info(logger, "%d", mensaje);

  void* memoria = malloc(tamanio);


  int conexiones[] = {fd_kernel_memory, -1}; //-1 es valor de corte
  terminar_programa(conexiones, logger, config);
}

void cargar_configuracion(char* path) {
    config = config_create(path);

    if (config == NULL) {
        perror("Archivo de configuracion de memory_stick no encontrado \n");
        abort();
    }

    valores_memory_stick.log_level = config_get_string_value(config, "LOG_LEVEL");
    valores_memory_stick.memory_delay = config_get_int_value(config, "MEMORY_DELAY");
}

