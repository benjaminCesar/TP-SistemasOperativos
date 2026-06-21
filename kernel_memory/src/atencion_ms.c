#include "../include/atencion_ms.h"

bool atender_memory_stick(int fd_ms) {
	uint8_t respuesta = 1;
	send(fd_ms, &respuesta, sizeof(uint8_t), 0);

	t_paquete* paquete = paquete_recv(fd_ms);
	if (paquete == NULL) return false;

	if (paquete->codigo_operacion != REGISTRAR_STICK) {
        log_error(logger, "Memory Stick mandó código inesperado: %d", paquete->codigo_operacion);
        paquete_destroy(paquete);
        return false;
    }

	//t_registrar_stick* rs = registrar_stick_deserializar(paquete->buffer);

	uint32_t tamanio = buffer_read_uint32(paquete->buffer);
	paquete_destroy(paquete);

	log_info(logger, "## Memory Stick de %u bytes Conectada", tamanio);
	registrar_stick(fd_ms, tamanio);

	//registrar_stick_destroy(rs);

	// Ya no hace falta loopear: la desconexión la detectan leer_de_stick/escribir_en_stick la próxima vez que se use este stick.
	
	// while(1) {
	// 	t_paquete* paquete = paquete_recv(fd_ms);
	// 	if(paquete == NULL){
	// 		desconectar_stick(fd_ms);
	// 		break;
	// 	}
		
	// 	paquete_destroy(paquete);
	// }

	return true;
}