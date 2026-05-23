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
				int pid = 0;
				cambiar_exec_a_block_por_pid(pid,&cola_exec);

				break;

				// Evaluamos los demas codigos de operacion
		
			default:
				// TODO manejar error de codigo operacion desconocido
				break;
		}

		paquete_destroy(paquete);
	}
}


// de EXEC a BLOCK
// Recorre la cola sin desencolar y modifica el estado si encuentra el PID
void cambiar_exec_a_block_por_pid(int pid_buscado, t_cola_proc* cola_exec) {
    if (cola_exec->frente == NULL) {
        log_debug(logger, "La cola EXEC está vacía.");
        return;
    }

    Nodo* actual = cola_exec->frente;

    while (actual != NULL) {
        if (actual->proceso->pid == pid_buscado) {
            if (actual->proceso->estadoP != EXEC) {
                log_debug(logger, "  PID %d no está en EXEC (estado actual: %d).\n", pid_buscado, actual->proceso->estadoP);
                return false;
            }

            // Cambiar estado
            actual->proceso->estadoP = BLOCK;
			log_debug(logger, "  PID %d se paso a: %d", pid_buscado, actual->proceso->estadoP);
            return true;
        }
        actual = actual->siguiente;
    }

    log_debug(logger, "  PID %d no encontrado en EXEC.\n", pid_buscado);
    return false;
}