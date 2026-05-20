#include "../include/atencion_cpu.h"

void atender_cpu(int fd_cpu) {
	uint8_t respuesta = 1;
	send(fd_cpu, &respuesta, sizeof(uint8_t), 0);
	log_info(logger, "## CPU <ID CPU> Conectada"); // TODO recibir ID CPU
}
