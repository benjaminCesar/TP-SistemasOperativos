#ifndef KM_GLOBALS_H_
#define KM_GLOBALS_H_

#include <stdint.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <pthread.h>

#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>
#include <pthread.h>
#include <stdint.h>

#include <utils/hello.h>
#include <conexiones/servidor.h>
#include <tads/paquete.h>
#include <tads/handshake.h>

// Comunicacion con KS
#include <tads/operaciones_km_ks.h>

// Comunicacion con CPU
#include <tads/peticion_instruccion.h>
#include <tads/peticion_contexto.h>
#include <tads/contexto_ejecucion.h>
#include <tads/instruccion_a_interpretar.h>
#include <tads/notificacion_stick.h>
#include <tads/memory_stick_alta.h>

// Comunicacion con MS
#include <tads/operaciones_km_ms.h>

// Comunicacion con SWAP
#include <tads/operaciones_km_swap.h>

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
    int id;
} t_cpu;

typedef struct {
    int fd;
    uint32_t base;
    uint32_t tamanio;
    int id;
    char* ip;
    char* puerto;
    bool conectado;
    pthread_mutex_t mutex_fd;
} t_memory_stick;

typedef struct {
    char* path_instrucciones;
    // Registros CPU
    t_contexto_ejecucion* contexto_ejecucion;
} t_proceso;

typedef struct {
    uint32_t base;
    uint32_t tamanio;
} t_hueco;

/* Estructura para lista segura */
 typedef struct 
{
    t_list* lista; 
    pthread_mutex_t mutex;
} t_lista;

// Conexiones
extern int fd_escucha;
extern int fd_kernel_scheduler;        
extern int fd_swap;
extern pthread_mutex_t mutex_fd_kernel_scheduler;
extern pthread_mutex_t mutex_envios_cpus;

// Variables Globales
extern t_km_config config_km;
extern t_log* logger;
extern t_config* config;

extern t_lista* lista_cpus;
extern t_lista* lista_procesos;
extern t_lista* lista_sticks;

extern pthread_mutex_t mutex_fd_swap;         // serializa send+recv sobre fd_swap
extern uint32_t swap_block_size;
extern uint32_t swap_tam_total;
extern uint32_t swap_cant_bloques;     // swap_tam_total / swap_block_size
extern bool* swap_bloques_libres;      // bitmap(array de bools, índice = número de bloque): true -> bloque libre
extern pthread_mutex_t mutex_swap_bloques;    // protege el bitmap

extern uint32_t tamanio_memoria_total; // Contador global de bytes disponibles

#endif