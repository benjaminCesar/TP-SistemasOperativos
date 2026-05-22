#include "../include/atencion_ks.h"

void atender_kernel_scheduler(int fd_ks) {
	uint8_t respuesta = 1;
	send(fd_ks, &respuesta, sizeof(uint8_t), 0);
	
	log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", fd_ks);

	// Ciclo escucha
	while(1) {
		t_paquete* paquete = paquete_recv(fd_ks);
		if(paquete == NULL) break;

		switch (paquete->codigo_operacion) {
			case PAQUETE:
				t_list* p_list = paquete_deserializar(paquete->buffer);

				// Hacemos lo que necesitemos

				list_destroy(p_list);
				break;

				// Evaluamos los demas codigos de operacion
		
			default:
				// TODO manejar error de codigo operacion desconocido
				break;
		}

		paquete_destroy(paquete);
	}
}