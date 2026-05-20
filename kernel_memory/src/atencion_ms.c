#include "../include/atencion_ms.h"

void atender_memory_stick(int fd_ms) {
	uint8_t respuesta = 1;
	send(fd_ms, &respuesta, sizeof(uint8_t), 0);

	// TODO recibir Tamaño
	log_info(logger, "## Memory Stick de <TAMAÑO> bytes Conectada"); 

	// Ciclo escucha
	while(1) {
		t_paquete* paquete = paquete_recv(fd_ms);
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