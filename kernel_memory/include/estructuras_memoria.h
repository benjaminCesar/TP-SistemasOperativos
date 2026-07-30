#ifndef ESTRUCTURAS_MEMORIA_H
#define ESTRUCTURAS_MEMORIA_H

#include "gestion_memoria.h" 

uint32_t espacio_libre_total(); //tamanio_memoria_total - suma de limites de todos los segmentos

t_list* obtener_segmentos_ordenados(); // → lista de t_segmento* de todos los procesos, ordenados por base

bool comparar_por_base(t_segmento* a, t_segmento* b);

t_list* calcular_huecos(t_list* segmentos); // → lista de t_hueco* con los espacios libres entre segmentos

t_hueco* seleccionar_hueco(t_list* huecos, uint32_t tamanio); // → Best Fit o Worst Fit según ALLOCATION_STRATEGY del config

bool comparar_por_tamanio_asc(t_hueco* a, t_hueco* b);

bool comparar_por_tamanio_desc(t_hueco* a, t_hueco* b);

bool buscar_hueco_para_tamanio(uint32_t tamanio, uint32_t* base_encontrada);
bool buscar_hueco_para_tamanio_sin_compactar(uint32_t tamanio, uint32_t* base_encontrada);

void compactar(); // -> en caso de haber espacio en memoria pero no ser este contiguo // TODO

void mover_segmento(uint32_t base_origen, uint32_t base_destino, uint32_t tamanio);

int crear_segmento_en(uint32_t pid, uint32_t id_segmento, uint32_t tamanio, uint32_t base); // → crea t_segmento y lo agrega a la tabla del proceso

int eliminar_segmento(uint32_t pid, uint32_t id_segmento); // → elimina t_segmento y lo saca de la tabla del proceso

int mmu_traducir(uint32_t pid, uint32_t dir_logica, uint32_t tamanio, uint32_t* dir_fisica); // → calcula direccion fisica a partir de una direccion logica

#endif