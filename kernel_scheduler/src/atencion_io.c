#include "../include/atencion_io.h"

void atender_io(int fd_io) {
	uint8_t respuesta = 1;
	send(fd_io, &respuesta, sizeof(uint8_t), 0);
}