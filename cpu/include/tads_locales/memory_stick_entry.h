#ifndef MEMORY_STICK_ENTRY_H_
#define MEMORY_STICK_ENTRY_H_

#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <pthread.h>
#include <commons/collections/list.h>

typedef struct {
    int socket_fd;       // conexión ya establecida con ese MS
    uint32_t base;       // dirección física donde empieza este MS
    uint32_t size;       // tamaño de este MS
    pthread_mutex_t mutex_socket; // serializa send+recv sobre esta conexión
} t_memory_stick_entry;

t_memory_stick_entry* memory_stick_entry_create(int socket_fd, uint32_t base, uint32_t size);
void memory_stick_entry_destroy(void* ms_entry);
bool _tiene_base_menor_que(void* a, void* b);
t_memory_stick_entry* memory_stick_entry_find_by_direccion_fisica(t_list* memory_sticks, uint32_t direccion_fisica);

#endif