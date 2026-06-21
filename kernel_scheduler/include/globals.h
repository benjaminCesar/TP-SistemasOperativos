#ifndef KS_GLOBALS_H_
#define KS_GLOBALS_H_

#include <stdint.h>
#include <sys/socket.h>
#include <pthread.h>
#include <limits.h>


#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>

#include <utils/hello.h>
#include <conexiones/cliente.h>
#include <conexiones/servidor.h>
#include <tads/paquete.h>
#include <tads/handshake.h>

extern int variable_global;
typedef struct {
    char* log_level;
    char*  planification_algorithm;
    char** queues_algorithms;
    int    rr_quantum; // tiempo en milisegundos que se debe esperar antes de finalizar el Quantum de una CPU.
    char*  queue_preemption;
    int    suspension_timeout;

    char*  puerto_escucha;
    char*  ip_km;
    char*  puerto_km;
} t_ks_config;

extern t_ks_config config_ks;
extern t_log* logger;
extern t_config* config;
extern int km_cliente;
extern int fd_escucha;

extern t_dictionary* dic_planif_procesos;

typedef enum {
  NEW,
  READY,
  READY_SUSP, //
  EXEC,
  BLOCK,
  BLOCK_SUSP, // 
  EXIT
} t_estado_proceso;

typedef enum {
  p_IO, // se atienden por FIFO
  p_CPU
} t_tipo_proc;


// diseño del proceso
typedef struct {
    int pid; // lo recibo de cpu
    int ppid; // si lo tiene entonces es hijo
    int prioridad; // de 0 .... 999, mas alto mas prioritario
    t_tipo_proc tipo;
    int index; // posicion en la lista
} t_process;

// para asignar los pids
static int next_pid = 0;


void init_planificacion(); 
int obtener_mayor_pid_todos_procesos();
int obtener_mayor_pid(t_estado_proceso tipoCola);
t_process* obtener_mayor_prioridad(t_estado_proceso tipoCola);
void finalizar_por_corrupcion();
char* estado_a_string(t_estado_proceso estado);
t_process* obtener_por_pid(t_estado_proceso tipoCola, int pid_buscado);

#endif