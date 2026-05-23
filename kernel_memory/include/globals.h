#ifndef KM_GLOBALS_H_
#define KM_GLOBALS_H_

#include <stdint.h>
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

typedef struct {
    uint32_t pid;
    char* path_instrucciones;
    // Registros CPU
    uint32_t PC;
    uint8_t  AX, BX, CX, DX;
    uint32_t EAX, EBX, ECX, EDX;
    uint32_t SI, DI;
    // Tabla de segmentos — Check 3
} t_proceso;

/* Estructura para lista segura */
 typedef struct 
{
    t_list* lista; 
    pthread_mutex_t mutex;
}t_lista;

// Conexiones
extern int fd_escucha;
extern int fd_kernel_scheduler;        
extern int fd_swap;

// Variables Globales
extern t_km_config config_km;
extern t_log* logger;
extern t_config* config;

extern t_lista* lista_cpus;
extern t_lista* lista_sticks;
extern t_lista* lista_procesos;

extern int swap_block_size;
extern int swap_tam_total;
extern uint32_t tamanio_memoria_total; // Contador global de bytes disponibles

#endif