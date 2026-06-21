#include "../include/globals.h"

int variable_global = 0;
t_ks_config config_ks;
t_log* logger = NULL;
t_config* config = NULL;
int km_cliente = 0;
int fd_escucha = 0;


// Inicializar colas y diccionario para manejar los 7 estados y demas...
void init_planificacion() {  

    log_debug(logger,"...iniciando planificacion...");
    dic_planif_procesos = dictionary_create();	

    t_list* newList = list_create();
    dictionary_put(	dic_planif_procesos, NEW, newList);

    t_list* ready = list_create();
    dictionary_put(	dic_planif_procesos, READY, ready); 

    t_list* readySus = list_create();
    dictionary_put(	dic_planif_procesos, READY_SUSP, readySus); 

    t_list* execs = list_create();
    dictionary_put(	dic_planif_procesos, EXEC, execs); 

    t_list* blocked = list_create();
    dictionary_put(	dic_planif_procesos, BLOCK, blocked);

    t_list* blockedSus = list_create();
    dictionary_put(	dic_planif_procesos, BLOCK_SUSP, blockedSus);

    t_list* finished = list_create();
    dictionary_put(	dic_planif_procesos, EXIT, finished);
} 

int obtener_mayor_pid_todos_procesos(){
    int mayorPid = -1;
    int colaNew = obtener_mayor_pid_de(&cola_new);
    if (mayorPid < colaNew)
        mayorPid = colaNew;
    int colaReady = obtener_mayor_pid_de(&cola_ready);
    if (mayorPid < colaReady)
        mayorPid = colaReady;
    int colaExec = obtener_mayor_pid_de(&cola_exec);
    if (mayorPid < colaExec)
        mayorPid = colaExec;
    return mayorPid;
}

// Obtener el PID más alto
int obtener_mayor_pid_de(t_cola_proc* cola_proc) {
    if (cola_proc == NULL || cola_proc->frente == NULL) {
        log_debug(logger, "La cola está vacía o es nula.");
        return -1;
    }

    int pid_max = -1;
    Nodo* actual = cola_proc->frente;

    while (actual != NULL) {
        if (actual->proceso->pid > pid_max) {
            pid_max = actual->proceso->pid;
        }
        actual = actual->siguiente;
    }

    if (pid_max == -1) {
        log_debug(logger,"No hay procesos en estado EXEC en la cola.\n");
        return -1;
    }

    log_debug(logger,"Mayor PID: %d\n", pid_max);
    return pid_max;
}