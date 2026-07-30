#include <conexiones/servidor.h>

int iniciar_servidor(char* puerto, t_log* logger) {
  int fd_escucha, err;

  struct addrinfo hints, *server_info;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE;

  err = getaddrinfo(NULL, puerto, &hints, &server_info);
  if (err != 0) {
    log_error(logger, "getaddrinfo: %s", gai_strerror(err));
    return -1; // Manejar el error en el caller
  }

  // Creamos el socket de escucha del servidor
  fd_escucha = socket(server_info->ai_family,
                        server_info->ai_socktype,
                        server_info->ai_protocol);
  if (fd_escucha == -1) {
    log_error(logger, "socket: %s", strerror(errno));
    freeaddrinfo(server_info);
    return -1; // Manejar el error en el caller
  }

  // Asociamos el socket a un puerto
  err = setsockopt(fd_escucha, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
  if (err == -1) {
    log_error(logger, "setsockopt: %s", strerror(errno));
    close(fd_escucha);
    freeaddrinfo(server_info);
    return -1; // Manejar el error en el caller
  }  

  err = bind(fd_escucha, server_info->ai_addr, server_info->ai_addrlen);
  if (err == -1) {
    log_error(logger, "bind: %s", strerror(errno));
    close(fd_escucha);
    freeaddrinfo(server_info);
    return -1; // Manejar el error en el caller
  }  

  // Escuchamos las conexiones entrantes
  err = listen(fd_escucha, SOMAXCONN);
  if (err == -1) {
    log_error(logger, "listen: %s", strerror(errno));
    close(fd_escucha);
    freeaddrinfo(server_info);
    return -1; // Manejar el error en el caller
  }

  freeaddrinfo(server_info);
  log_trace(logger, "Listo para escuchar a mi cliente");

  return fd_escucha;
}

int esperar_cliente(int socket_servidor, t_log* logger) {
    int socket_cliente;
    do {
        socket_cliente = accept(socket_servidor, NULL, NULL);
        if (socket_cliente == -1) {
            if (errno == EINTR || errno == ECONNABORTED) {
                // Errores recuperables: reintentar
                continue;
            }
            /* EBADF/EINVAL son el resultado normal cuando otro hilo cierra
             * o hace shutdown del socket de escucha durante el apagado. */
            if (errno == EBADF || errno == EINVAL) return -1;

            log_error(logger, "accept: %s", strerror(errno));
            return -1; // Manejar el error en el caller
        }
    } while (socket_cliente == -1);

    log_trace(logger, "Se conecto un cliente!");
    return socket_cliente;
}