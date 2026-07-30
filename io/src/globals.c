#include "../include/globals.h"

t_io_config config_io;
t_log* logger = NULL;
t_config* config = NULL;
t_io_tipo tipo_io = IO_TIPO_INVALIDO;
int ks_cliente = -1;

char* io_tipo_to_string(t_io_tipo tipo_io) {
    switch (tipo_io) {
        case IO_TIPO_STDIN: return "STDIN";
        case IO_TIPO_STDOUT: return "STDOUT";
        case IO_TIPO_SLEEP: return "SLEEP";
        default: return "DESCONOCIDO";
    }
}

t_io_tipo io_tipo_from_string(char* tipo_io) {
    if (strcmp(tipo_io, "STDIN") == 0) return IO_TIPO_STDIN;
    if (strcmp(tipo_io, "STDOUT") == 0) return IO_TIPO_STDOUT;
    if (strcmp(tipo_io, "SLEEP") == 0) return IO_TIPO_SLEEP;
    return IO_TIPO_INVALIDO;
}

bool io_tipo_es_valido(t_io_tipo tipo_io) {
    return tipo_io == IO_TIPO_STDIN || tipo_io == IO_TIPO_STDOUT || tipo_io == IO_TIPO_SLEEP;
}