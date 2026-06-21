#ifndef MMU_H_
#define MMU_H_

#include "../globals.h"
#include "resultado_execute.h"

typedef struct {
    uint32_t direccion_fisica;
    uint32_t segmento_tamanio;
    t_tipo_resultado tipo;
} traducir_direccion_result;

traducir_direccion_result* traducir_direccion_logica(uint32_t direccion_logica, uint32_t bytes_a_acceder);

traducir_direccion_result* traducir_direccion_result_create(uint32_t direccion_fisica, uint32_t segmento_tamanio, t_tipo_resultado tipo);
void traducir_direccion_result_destroy(traducir_direccion_result* resultado);

#endif