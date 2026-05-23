#include <utils/hello.h>
#include <commons/config.h>
#include <commons/log.h>
#include <commons/collections/list.h>


const int TOT_ARGS = 2;


void cargar_configuracion(char* path_config);
void conectarse_a_kernel_memory();
void* atender_cliente(void* fd_conexion_ptr);
void finalizar_modulo();