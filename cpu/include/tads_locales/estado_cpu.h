#ifndef ESTADO_CPU_H_
#define ESTADO_CPU_H_

#include <stdbool.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdint.h>

#include <tads/interrupcion.h>
#include <tads/contexto_ejecucion.h>
#include <tads/instruccion_a_interpretar.h>

typedef struct {
    uint32_t pid_actual;               // PID actual en ejecución
    
    bool hay_proceso;                 // indica si hay un proceso cargado en CPU. Si PID tiene un valor válido
    bool hay_interrupcion;
      
    pthread_mutex_t mutex;
    
    sem_t sem_recepcion_pid;    // señaliza que llegó un nuevo PID
    sem_t sem_recepcion_contexto; // señaliza que llegó un nuevo contexto de ejecucion
    sem_t sem_recepcion_instruccion; // señaliza que llegó una nueva instruccion a interpretar
    sem_t sem_contexto_guardado; // confirma que Kernel Memory persistió el contexto

    t_contexto_ejecucion* contexto_pendiente; // contexto de ejecucion del proceso actualmente en CPU. Puede ser NULL si no hay proceso cargado
    t_instruccion_a_interpretar* instruccion_pendiente; // instruccion que se está ejecutando actualmente en CPU. Puede ser NULL si no hay instruccion cargada
    t_interrupcion* interrupcion_pendiente; // interrupcion que se está atendiendo actualmente en CPU. Puede ser NULL si no hay interrupcion cargada
} t_estado_cpu;

t_estado_cpu* estado_cpu_create();
void estado_cpu_destroy(t_estado_cpu* estado);

// Cuidado que esta funcion tiene mutex internos
void estado_cpu_reset(t_estado_cpu* estado);

#endif