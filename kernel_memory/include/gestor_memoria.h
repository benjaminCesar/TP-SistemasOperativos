#ifndef GESTOR_MEMORIA_H_
#define GESTOR_MEMORIA_H_

#include "../../utils/include/init.h"
#include "../../utils/include/servidor.h"
#include "../../utils/include/cliente.h"
#include <pthread.h>   
#include <commons/collections/list.h>

// Variables globales
extern t_log*            memoria_logger;
extern t_config*         kernel_memory_config;
extern char*             puerto_escucha;
extern int               segment_max_size;
extern char*             allocation_strategy;
extern int               instruction_delay;
extern int               compaction_delay;
extern char*             scripts_basepath;
extern t_log_level       log_level;
extern int               fd_escucha;
extern int               fd_scheduler;
extern int               fd_swap;

/* Estructura para lista de las colas de estados */
typedef struct 
{
    t_list* lista; 
    pthread_mutex_t mutex;
}t_lista;

extern t_lista*          lista_cpus;
extern t_lista*          lista_sticks;

#endif