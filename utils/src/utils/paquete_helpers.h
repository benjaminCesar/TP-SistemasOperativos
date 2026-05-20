#ifndef UTILS_PAQUETE_HELPERS_H_
#define UTILS_PAQUETE_HELPERS_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/socket.h>

int send_all(int socket, void* buffer, uint32_t size);

int recv_all(int socket, void* buffer, uint32_t size);

#endif