#ifndef KS_ATENCION_IO_H_
#define KS_ATENCION_IO_H_

#include "globals.h"

void atender_io(int fd_io);
void cambiar_exec_a_block_por_pid(int pid_buscado, t_cola_proc* cola_exec);

#endif