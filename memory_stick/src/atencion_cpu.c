#include "../include/atencion_cpu.h"

void atender_cpu(int fd_cpu) {
	uint8_t respuesta = 1;
	send(fd_cpu, &respuesta, sizeof(uint8_t), 0);

	// TODO recibir ID CPU
	log_info(logger, "## CPU <ID CPU> Conectada"); 

    // Ciclo escucha
	while(1) {
		t_paquete* paquete = paquete_recv(fd_cpu);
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