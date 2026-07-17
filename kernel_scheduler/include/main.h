#include <utils/hello.h>
#include <commons/config.h>
#include <commons/log.h>
#include <commons/collections/list.h>


const int TOT_ARGS = 2;

void intiAlgoritmosPlanificacion(t_log* logger);
void crear_proc_inicial();
void cargar_configuracion(char* path_config);
void conectarse_a_kernel_memory();
void finalizar_modulo();
