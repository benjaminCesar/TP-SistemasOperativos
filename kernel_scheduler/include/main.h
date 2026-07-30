#ifndef KS_MAIN_H_
#define KS_MAIN_H_

#include "globals.h"

void cargar_configuracion(char* path_config);
void conectarse_a_kernel_memory(void);
void finalizar_modulo(void);
void* atender_cliente(void* fd_conexion_ptr);

#endif
