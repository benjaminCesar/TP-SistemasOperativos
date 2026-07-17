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

				int pid = 0;
				cambiar_exec_a_block_por_pid(pid);

				break;

				// Evaluamos los demas codigos de operacion
		
			default:
				// TODO manejar error de codigo operacion desconocido
				break;
		}

		paquete_destroy(paquete);
	}
}


// pasa de EXEC a BLOCK
void cambiar_exec_a_block_por_pid(int pid_buscado) {

    t_process* execProc = obtener_por_pid(EXEC, pid_buscado);
    log_debug(logger,"Quitando proceso de EXEC, pid: %d",execProc->pid);
    list_remove(execProc, execProc->index);

    log_debug(logger,"Pasando proceso a BLOCK, pid: %d",execProc->pid);
    t_list* procesos = (t_list*) dictionary_get(dic_planif_procesos, estado_a_string(BLOCK));
    execProc->index = list_add(procesos, execProc);
}