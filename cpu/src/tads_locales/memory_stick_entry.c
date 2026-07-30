#include "../include/tads_locales/memory_stick_entry.h"

t_memory_stick_entry* memory_stick_entry_create(int socket_fd, uint32_t base, uint32_t size) {
    t_memory_stick_entry* ms_entry = malloc(sizeof(t_memory_stick_entry));
    if (ms_entry == NULL) return NULL;
    ms_entry->socket_fd = socket_fd;
    ms_entry->base = base;
    ms_entry->size = size;
    pthread_mutex_init(&ms_entry->mutex_socket, NULL);
    return ms_entry;
}

void memory_stick_entry_destroy(void* ms_entry) {
    if (ms_entry == NULL) return;
    t_memory_stick_entry* entry = ms_entry;
    if (entry->socket_fd >= 0) close(entry->socket_fd);
    pthread_mutex_destroy(&entry->mutex_socket);
    free(entry);
}

bool _tiene_base_menor_que(void* a, void* b) {
    t_memory_stick_entry* ms_entry_a = a;
    t_memory_stick_entry* ms_entry_b = b;
    return ms_entry_a->base < ms_entry_b->base;
}

// Usar con mutex_memory_sticks tomado.
t_memory_stick_entry* memory_stick_entry_find_by_direccion_fisica(
    t_list* sticks, uint32_t direccion_fisica) {
    for (int i = 0; i < list_size(sticks); i++) {
        t_memory_stick_entry* entry = list_get(sticks, i);
        uint64_t fin = (uint64_t) entry->base + entry->size;
        if (direccion_fisica >= entry->base && (uint64_t) direccion_fisica < fin)
            return entry;
    }
    return NULL;
}
