#ifndef KS_GLOBALS_H_
#define KS_GLOBALS_H_

#include <stdint.h>
#include <sys/socket.h>
#include <pthread.h>
#include <limits.h>


#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>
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

typedef enum {
  NEW,
  READY,
  SUSP_READY, //
  BLOCK,
  SUSP_BLOCK, // 
  EXEC
} t_estado_proceso;

typedef enum {
  ALTA, MEDIA, BAJA
} t_proc_prioridad;
typedef struct {
    int pid;
    t_proc_prioridad prioridad;
    t_estado_proceso estadoP;
} t_process;

// Nodo de la cola FIFO  
typedef struct Nodo {  
    t_process* proceso;  
    struct Nodo* siguiente;  
} Nodo;  

// Cola FIFO  
typedef struct {  
    Nodo* frente;  
    Nodo* final;  
    int cantidad;  
} t_cola_proc;  


extern t_cola_proc cola_new, cola_ready, cola_exec; 


void init_cola(t_cola_proc* cola); 
int obtener_mayor_pid_todos_procesos();
int obtener_mayor_pid_de(t_cola_proc* cola_proc);

#endif