#include "../include/tads_locales/mmu.h"

// Usar funcion encerrada entre mutex, ya que accede a cpu_estado
traducir_direccion_result* traducir_direccion_logica(uint32_t direccion_logica, uint32_t bytes_a_acceder) {
    t_tipo_resultado tipo_resultado = RES_CONTINUAR;

    uint32_t num_segmento = (uint32_t)floor(direccion_logica / tam_max_segmento);
    uint32_t desplazamiento_segmento = (uint32_t)(direccion_logica % tam_max_segmento);
    t_segmento* segmento = list_get(cpu_estado->contexto_pendiente->tabla_segmentos, num_segmento); // TODO verificar si num_segmento corresponde a la posicion o al id del segmento (en caso de se el id, usar list_find)
    uint32_t direccion_fisica = segmento->base + desplazamiento_segmento; // TODO verificar que la formula sea correcta. segmento->base deberia ser la direccion fisica de inicio del segmento

    // verificar seg_fault
    uint32_t segmento_tamanio = segmento->limite - segmento->base;
    if (desplazamiento_segmento + bytes_a_acceder > segmento_tamanio) {
        tipo_resultado = RES_SEG_FAULT;
    }

    return traducir_direccion_result_create(direccion_fisica, segmento_tamanio, tipo_resultado);
}

traducir_direccion_result* traducir_direccion_result_create(uint32_t direccion_fisica, uint32_t segmento_tamanio, t_tipo_resultado tipo) {
    traducir_direccion_result* resultado = malloc(sizeof(traducir_direccion_result));
    resultado->direccion_fisica = direccion_fisica;
    resultado->segmento_tamanio = segmento_tamanio;
    resultado->tipo = tipo;
    return resultado;
}

void traducir_direccion_result_destroy(traducir_direccion_result* resultado) {
    free(resultado);
}