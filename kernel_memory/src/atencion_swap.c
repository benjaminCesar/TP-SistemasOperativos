#include "../include/atencion_swap.h"

void atender_swap(int fd_swap) {
	uint8_t respuesta = 1;
	send(fd_swap, &respuesta, sizeof(uint8_t), 0);

	// Ciclo escucha
	while(1) {
		t_paquete* paquete = paquete_recv(fd_swap);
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
