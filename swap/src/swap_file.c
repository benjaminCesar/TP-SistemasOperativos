#include "../include/swap_file.h"
#include <stdlib.h>

FILE* swap_file_open(char* path, int size) {
    FILE* archivo_swap = fopen(path, "rb+");

    if (archivo_swap == NULL) {
        archivo_swap = fopen(path, "wb+");
        if (archivo_swap == NULL) {
            return NULL;
        }
    }

    fseek(archivo_swap, size - 1, SEEK_SET);
    fputc('\0', archivo_swap);
    fflush(archivo_swap);
    rewind(archivo_swap);

    return archivo_swap;
}