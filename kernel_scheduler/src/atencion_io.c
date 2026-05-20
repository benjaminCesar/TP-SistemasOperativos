#include "../include/atencion_io.h"

void atender_io(int fd_io) {
	uint8_t respuesta = 1;
	send(fd_io, &respuesta, sizeof(uint8_t), 0);

    // Ciclo escucha
	while(1) {
		t_paquete* paquete = paquete_recv(fd_io);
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