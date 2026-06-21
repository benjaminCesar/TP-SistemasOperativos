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
    t_dictionary* dic_planif_procesos = dictionary_create();	

    t_list* newList = list_create();
    dictionary_put(	dic_planif_procesos, estado_a_string(NEW), newList);

    t_list* ready = list_create();
    dictionary_put(	dic_planif_procesos, estado_a_string(READY), ready); 

    t_list* readySus = list_create();
    dictionary_put(	dic_planif_procesos, estado_a_string(READY_SUSP), readySus); 

    t_list* execs = list_create();
    dictionary_put(	dic_planif_procesos, estado_a_string(EXEC), execs); 

    t_list* blocked = list_create();
    dictionary_put(	dic_planif_procesos, estado_a_string(BLOCK), blocked);

    t_list* blockedSus = list_create();
    dictionary_put(	dic_planif_procesos, estado_a_string(BLOCK_SUSP), blockedSus);

    t_list* finished = list_create();
    dictionary_put(	dic_planif_procesos, estado_a_string(EXIT), finished);
} 

int obtener_mayor_pid_todos_procesos(){
    int _mayorPid = -1;
    int colaNew = obtener_mayor_pid(NEW);
    if (_mayorPid < colaNew)
        _mayorPid = colaNew;
    int colaReady = obtener_mayor_pid(READY);
    if (_mayorPid < colaReady)
        _mayorPid = colaReady;
    int colaReadySus = obtener_mayor_pid(READY_SUSP);
    if (_mayorPid < colaReadySus)
        _mayorPid = colaReadySus;
    int colaExec = obtener_mayor_pid(EXEC);
    if (_mayorPid < colaExec)
        _mayorPid = colaExec;
    int colaBlock = obtener_mayor_pid(BLOCK);
    if (_mayorPid < colaBlock)
        _mayorPid = colaBlock;
    int colaBlockSus = obtener_mayor_pid(BLOCK_SUSP);
    if (_mayorPid < colaBlockSus)
        _mayorPid = colaBlockSus;
    int colaExit = obtener_mayor_pid(EXIT);
    if (_mayorPid < colaExit)
        _mayorPid = colaExit;  
    return _mayorPid;
}

// Obtener el PID más alto
int obtener_mayor_pid(t_estado_proceso tipoCola) {

    t_list* procesos = (t_list*) dictionary_get(dic_planif_procesos, estado_a_string(tipoCola));
    int size = list_size(procesos);
    log_debug(logger, "cant procesos -> %d, tipo de cola -> %d",size,tipoCola);

    if (size != NULL && size > 0){
        int max_pid = -1;

        for (int i = 0; i < size; i++) {
            t_process* proc = (t_process*) list_get(procesos, i);
            if (proc->pid > max_pid) {
                max_pid = proc->pid;
            }
        }
        return max_pid;
    }

    return -1;

}


t_process* obtener_mayor_prioridad(t_estado_proceso tipoCola) {

    t_list* procesos = (t_list*) dictionary_get(dic_planif_procesos, estado_a_string(tipoCola));
    int size = list_size(procesos);
    log_debug(logger, "cant procesos -> %d, tipo de cola -> %d",size,tipoCola);
    t_process* max_proc = NULL;

    if (size != NULL && size > 0){

        for (int i = 0; i < list_size(size); i++) {
            t_process* proc = (t_process*) list_get(procesos, i);
            if (max_proc == NULL || proc->prioridad > max_proc->prioridad) {
                max_proc = proc;
            }
        }
    }
    return max_proc;
}

t_process* obtener_por_pid(t_estado_proceso tipoCola, int pid_buscado) {

    t_list* procesos = (t_list*) dictionary_get(dic_planif_procesos, estado_a_string(tipoCola));
    int size = list_size(procesos);
    log_debug(logger, "cant procesos -> %d, tipo de cola -> %d",size,tipoCola);
    t_process* max_proc = NULL;

    if (size != NULL && size > 0){

        for (int i = 0; i < list_size(size); i++) {
            t_process* proc = (t_process*) list_get(procesos, i);
            if (max_proc == NULL || proc->pid > max_proc->pid) {
                max_proc = proc;
            }
        }
    }
    return max_proc;
}

char* estado_a_string(t_estado_proceso estado) {
    switch (estado) {
        case NEW:          return "NEW";
        case READY:        return "READY";
        case READY_SUSP:   return "READY_SUSP";
        case EXEC:         return "EXEC";
        case BLOCK:        return "BLOCK";
        case BLOCK_SUSP:   return "BLOCK_SUSP";
        case EXIT:         return "EXIT";
        default:           return "DESCONOCIDO";
    }
}

// TODO - Blue Screen of Death 
void finalizar_por_corrupcion(){

    
}
