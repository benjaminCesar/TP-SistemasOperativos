#include "../include/atencion_swap.h"

void atender_swap(int fd_swap) {
	uint8_t respuesta = 1;
	send(fd_swap, &respuesta, sizeof(uint8_t), 0);
}
