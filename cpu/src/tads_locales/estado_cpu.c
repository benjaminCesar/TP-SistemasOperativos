#include "../include/tads_locales/estado_cpu.h"


// TODO actualizarlas
t_estado_cpu* estado_cpu_create() {
    t_estado_cpu* estado = malloc(sizeof(t_estado_cpu));

    estado->hay_proceso = false;
    estado->pid_actual = 0;
    estado->hay_interrupcion = false;
    estado->contexto_pendiente = NULL;
    estado->instruccion_pendiente = NULL;

    pthread_mutex_init(&estado->mutex, NULL);
    sem_init(&estado->sem_recepcion_pid, 0, 0);
    sem_init(&estado->sem_recepcion_contexto, 0, 0);
    sem_init(&estado->sem_recepcion_interrupcion, 0, 0);

    return estado;
}

void estado_cpu_destroy(t_estado_cpu* estado) {
    if (estado->contexto != NULL)
        contexto_ejecucion_destroy(estado->contexto);
    if (estado->instruccion_pendiente != NULL)
        instruccion_destroy(estado->instruccion_pendiente);

    pthread_mutex_destroy(&estado->mutex);
    sem_destroy(&estado->sem_recepcion_pid);
    sem_destroy(&estado->sem_recepcion_contexto);
    sem_destroy(&estado->sem_recepcion_instruccion);

    free(estado);
}

