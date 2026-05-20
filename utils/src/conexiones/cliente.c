#include <conexiones/cliente.h>

int crear_conexion(char *ip, char* puerto, t_log* logger) {
  int err;
  struct addrinfo hints;
  struct addrinfo *server_info;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = 0;

  err = getaddrinfo(ip, puerto, &hints, &server_info);
  if (err != 0) {
    log_error(logger, "getaddrinfo: %s", gai_strerror(err));
    return -1; // Manejar el error en el caller
  }

  // Ahora vamos a crear el socket.
  int socket_cliente = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);
  if (socket_cliente == -1) {
    log_error(logger, "socket: %s", strerror(errno));
    freeaddrinfo(server_info);
    return -1; // Manejar el error en el caller
  }

  // Ahora que tenemos el socket, vamos a conectarlo
  err = connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);
  if (err == -1) {
    log_error(logger, "connect: %s", strerror(errno));
    close(socket_cliente);
    freeaddrinfo(server_info);
    return -1; // Manejar el error en el caller
  }

  freeaddrinfo(server_info);
  return socket_cliente;
}

void liberar_conexion(int socket_cliente) {
  close(socket_cliente);
}