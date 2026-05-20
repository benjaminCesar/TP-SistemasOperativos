#ifndef KM_GLOBALS_H_
#define KM_GLOBALS_H_

#include <commons/config.h>
#include <commons/log.h>
#include <pthread.h>
#include <stdint.h>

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


typedef struct {
    int fd;
    uint32_t tamanio;
    int id;
}t_memory_stick;

/* Estructura para lista segura */
 typedef struct 
{
    t_list* lista; 
    pthread_mutex_t mutex;
}t_lista;

// Variables Globales
extern t_km_config config_km;
extern t_log* logger;
extern t_config* config;

extern t_lista* lista_cpus;
extern t_lista* lista_sticks;

extern uint32_t tamanio_memoria_total; // Contador global de bytes disponibles
extern int fd_kernel_scheduler;        // Socket para avisarle al Scheduler (se setea cuando él se conecta)

#endif