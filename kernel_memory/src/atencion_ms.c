#include "../include/atencion_ms.h"

void atender_memory_stick(int fd_ms) {
	uint8_t respuesta = 1;
	send(fd_ms, &respuesta, sizeof(uint8_t), 0);
	log_info(logger, "## Memory Stick de <TAMAÑO> bytes Conectada"); // TODO recibir Tamaño
}