#include "../include/globals.h"

t_io_config config_io;
t_log* logger = NULL;
t_config* config = NULL;
t_io_tipo tipo_io = IO_TIPO_INVALIDO;
int ks_cliente = -1;

char* io_tipo_to_string(t_io_tipo tipo_io) {
    switch (tipo_io) {
        case STDIN: return "STDIN";
        case STDOUT: return "STDOUT";
        case SLEEP: return "SLEEP";
        default: return "DESCONOCIDO";
    }
}

t_io_tipo io_tipo_from_string(char* tipo_io) {
    if (strcmp(tipo_io, "STDIN") == 0) return STDIN;
    if (strcmp(tipo_io, "STDOUT") == 0) return STDOUT;
    if (strcmp(tipo_io, "SLEEP") == 0) return SLEEP;
    return IO_TIPO_INVALIDO;
}

bool io_tipo_es_valido(t_io_tipo tipo_io) {
    return tipo_io == STDIN || tipo_io == STDOUT || tipo_io == SLEEP;
}