#include "../include/tads_locales/resultado_execute.h"

t_resultado_execute *resultado_execute_create(t_tipo_resultado tipo, bool modifico_pc) {
    t_resultado_execute *resultado = malloc(sizeof(t_resultado_execute));
    resultado->tipo = tipo;
    resultado->modifico_pc = modifico_pc;
    return resultado;
}

void resultado_execute_destroy(t_resultado_execute *resultado) {
    free(resultado);
}