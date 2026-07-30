#include "../include/tads_locales/estado_cpu.h"


// TODO actualizarlas
t_estado_cpu* estado_cpu_create() {
    t_estado_cpu* estado = malloc(sizeof(t_estado_cpu));

    estado->pid_actual = 0;

    estado->hay_proceso = false;
    estado->hay_interrupcion = false;
    
    pthread_mutex_init(&estado->mutex, NULL);
    
    sem_init(&estado->sem_recepcion_pid, 0, 0);
    sem_init(&estado->sem_recepcion_contexto, 0, 0);
    sem_init(&estado->sem_recepcion_instruccion, 0, 0);
    sem_init(&estado->sem_contexto_guardado, 0, 0);
    
    estado->contexto_pendiente = NULL;
    estado->instruccion_pendiente = NULL;
    estado->interrupcion_pendiente = NULL;
    return estado;
}

void estado_cpu_destroy(t_estado_cpu* estado) {
    if (estado->contexto_pendiente != NULL)
        contexto_ejecucion_destroy(estado->contexto_pendiente);
    if (estado->instruccion_pendiente != NULL)
        instruccion_a_interpretar_destroy(estado->instruccion_pendiente);
    if (estado->interrupcion_pendiente != NULL)
        interrupcion_destroy(estado->interrupcion_pendiente);

    pthread_mutex_destroy(&estado->mutex);

    sem_destroy(&estado->sem_recepcion_pid);
    sem_destroy(&estado->sem_recepcion_contexto);
    sem_destroy(&estado->sem_recepcion_instruccion);
    sem_destroy(&estado->sem_contexto_guardado);

    free(estado);
}


void estado_cpu_reset(t_estado_cpu* estado) {
    pthread_mutex_lock(&estado->mutex);
    
    estado->pid_actual = 0;
    estado->hay_proceso = false;
    estado->hay_interrupcion = false;
    
    if (estado->contexto_pendiente != NULL) {
        contexto_ejecucion_destroy(estado->contexto_pendiente);
        estado->contexto_pendiente = NULL;
    }
    if (estado->instruccion_pendiente != NULL) {
        instruccion_a_interpretar_destroy(estado->instruccion_pendiente);
        estado->instruccion_pendiente = NULL;
    }
    if (estado->interrupcion_pendiente != NULL) {
        interrupcion_destroy(estado->interrupcion_pendiente);
        estado->interrupcion_pendiente = NULL;
    }
    
    pthread_mutex_unlock(&estado->mutex);
}
