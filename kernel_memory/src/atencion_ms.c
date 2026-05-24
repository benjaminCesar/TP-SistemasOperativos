#include "../include/atencion_ms.h"

void atender_memory_stick(int fd_ms) {
	uint8_t respuesta = 1;
	send(fd_ms, &respuesta, sizeof(uint8_t), 0);

	// TODO recibir Tamaño
	//uint32_t tamanio = buffer_read_uint32(paquete->buffer);
	log_info(logger, "## Memory Stick de <TAMAÑO> bytes Conectada");
	//registrar_stick(fd_ms, tamanio);

	// Ciclo escucha
	while(1) {
		t_paquete* paquete = paquete_recv(fd_ms);
		if(paquete == NULL){
			desconectar_stick(fd_ms);
			break;
		}
		
		paquete_destroy(paquete);
	}
}