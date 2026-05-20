#ifndef KM_GLOBALS_H_
#define KM_GLOBALS_H_

#include <commons/config.h>
#include <commons/log.h>

extern int variable_global;

typedef struct {
    char* log_level;
    int   segment_max_size;
    char* allocation_strategy;
    int   instrucion_delay;
    int   compaction_delay;
    char* scripts_basepath;

    char* puerto_escucha;
} t_km_config;

extern t_km_config config_km;
extern t_log* logger;
extern t_config* config;

/* Estructura para lista de las colas de estados */
// typedef struct 
// {
//     t_list* lista; 
//     pthread_mutex_t mutex;
// }t_lista;

// extern t_lista*          lista_cpus;
// extern t_lista*          lista_sticks;


#endif