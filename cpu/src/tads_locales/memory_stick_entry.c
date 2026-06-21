#include "../include/tads_locales/memory_stick_entry.h"

t_memory_stick_entry* memory_stick_entry_create(int socket_fd, uint32_t base, uint32_t size) {
    t_memory_stick_entry* ms_entry = malloc(sizeof(t_memory_stick_entry));
    ms_entry->socket_fd = socket_fd;
    ms_entry->base = base;
    ms_entry->size = size;
    return ms_entry;
}

void memory_stick_entry_destroy(void* ms_entry) {
    t_memory_stick_entry* ms_entry_casted = (t_memory_stick_entry*) ms_entry;
    close(ms_entry_casted->socket_fd);
    free(ms_entry_casted);
}

bool _tiene_base_menor_que(void* a, void* b) {
    t_memory_stick_entry* ms_entry_a = (t_memory_stick_entry*) a;
    t_memory_stick_entry* ms_entry_b = (t_memory_stick_entry*) b;
    return ms_entry_a->base < ms_entry_b->base;
}

// usar entre mutex, ya que accede a la lista de memory sticks
t_memory_stick_entry* memory_stick_entry_find_by_direccion_fisica(t_list* memory_sticks, uint32_t direccion_fisica) {
    bool _contiene_direccion_fisica(void* ptr) {
        t_memory_stick_entry* ms_entry = (t_memory_stick_entry*) ptr;
        return ms_entry->base <= direccion_fisica && direccion_fisica < ms_entry->base + ms_entry->size;
    }
    return list_find(memory_sticks, _contiene_direccion_fisica);
}