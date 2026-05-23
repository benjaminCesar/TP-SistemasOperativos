#ifndef INICIALIZAR_MEMORIA_H
#define INICIALIZAR_MEMORIA_H

#include "globals.h"
#include "estructuras_memoria.h"
#include "comunicaciones.h"
#include <conexiones/servidor.h>
#include <pthread.h>

void inicializar_memoria(char* path_config);
void inicializar_logs();
void inicializar_configs(char* path_config);
void inicializar_estructuras_memoria();
void iniciar_servidor_memoria();
void atender_conexiones_memoria();
void inicializar_listas_con_mutex();
void terminar_colas_con_mutex();

// void inicializarMemoriaUsuario();
// void liberarMemoriaUsuario();
//void terminar_programa();
void finalizar_modulo();

#endif