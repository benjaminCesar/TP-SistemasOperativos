#include "../include/tads_locales/resultado_execute.h"

t_resultado_execute *resultado_execute_create(t_tipo_resultado tipo, bool modifico_pc) {
    t_resultado_execute *resultado = malloc(sizeof(t_resultado_execute));
    resultado->tipo             = tipo;
    resultado->modifico_pc      = modifico_pc;
    resultado->direccion_fisica = 0; // valor por defecto
    resultado->tamanio          = 0;          // valor por defecto
    return resultado;
}

t_resultado_execute *resultado_execute_create_sobrecarga(t_tipo_resultado tipo, bool modifico_pc, uint32_t direccion_fisica, uint32_t tamanio) {
    t_resultado_execute *resultado = malloc(sizeof(t_resultado_execute));
    resultado->tipo             = tipo;
    resultado->modifico_pc      = modifico_pc;
    resultado->direccion_fisica = direccion_fisica;
    resultado->tamanio          = tamanio;
    return resultado;
}

void resultado_execute_destroy(t_resultado_execute *resultado) {
    free(resultado);
}