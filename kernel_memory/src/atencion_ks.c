#include "../include/atencion_ks.h"

void atender_kernel_scheduler(int fd_ks) {
	uint8_t respuesta = 1;
	send(fd_ks, &respuesta, sizeof(uint8_t), 0);
	log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_ks);
}