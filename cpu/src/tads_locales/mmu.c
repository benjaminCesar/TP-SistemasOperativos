#include "../include/tads_locales/mmu.h"

// Debe invocarse con cpu_estado->mutex tomado.
traducir_direccion_result* traducir_direccion_logica(uint32_t direccion_logica,
                                                     uint32_t bytes_a_acceder) {
    if (tam_max_segmento <= 0 || cpu_estado == NULL ||
        cpu_estado->contexto_pendiente == NULL) {
        return traducir_direccion_result_create(0, 0, RES_SEG_FAULT);
    }

    uint32_t id_segmento = direccion_logica / (uint32_t) tam_max_segmento;
    uint32_t desplazamiento = direccion_logica % (uint32_t) tam_max_segmento;
    t_segmento* segmento = NULL;

    t_list* tabla = cpu_estado->contexto_pendiente->tabla_segmentos;
    for (int i = 0; i < list_size(tabla); i++) {
        t_segmento* candidato = list_get(tabla, i);
        if (candidato->id == id_segmento) {
            segmento = candidato;
            break;
        }
    }

    if (segmento == NULL || segmento->suspendido) {
        return traducir_direccion_result_create(0, 0, RES_SEG_FAULT);
    }

    // En este TP, limite representa el tamaño del segmento, no base+size.
    uint32_t segmento_tamanio = segmento->limite;
    uint64_t fin_acceso = (uint64_t) desplazamiento + bytes_a_acceder;
    if (fin_acceso > segmento_tamanio) {
        return traducir_direccion_result_create(0, segmento_tamanio, RES_SEG_FAULT);
    }

    uint64_t fisica = (uint64_t) segmento->base + desplazamiento;
    if (fisica > UINT32_MAX) {
        return traducir_direccion_result_create(0, segmento_tamanio, RES_SEG_FAULT);
    }

    return traducir_direccion_result_create((uint32_t) fisica,
                                             segmento_tamanio,
                                             RES_CONTINUAR);
}

traducir_direccion_result* traducir_direccion_result_create(
    uint32_t direccion_fisica, uint32_t segmento_tamanio, t_tipo_resultado tipo) {
    traducir_direccion_result* resultado = malloc(sizeof(traducir_direccion_result));
    if (resultado == NULL) return NULL;
    resultado->direccion_fisica = direccion_fisica;
    resultado->segmento_tamanio = segmento_tamanio;
    resultado->tipo = tipo;
    return resultado;
}

void traducir_direccion_result_destroy(traducir_direccion_result* resultado) {
    free(resultado);
}
