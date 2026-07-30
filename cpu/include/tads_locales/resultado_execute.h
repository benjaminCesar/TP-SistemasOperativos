#ifndef RESULTADO_EXECUTE_H_
#define RESULTADO_EXECUTE_H_

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>

typedef enum {
    RES_CONTINUAR  = 0,
    RES_SYSCALL    = 1,
    RES_SEG_FAULT  = 2,
} t_tipo_resultado;
 
typedef struct {
    t_tipo_resultado tipo;
    bool             modifico_pc;      /* true si execute ya actualizó el PC */
    uint32_t         direccion_fisica; /* valor de dirección validado; en IO se conserva la lógica */
    uint32_t         tamanio;          /* se usa en syscalls que requieren traduccion */
} t_resultado_execute;

t_resultado_execute *resultado_execute_create(t_tipo_resultado tipo, bool modifico_pc);
t_resultado_execute *resultado_execute_create_sobrecarga(t_tipo_resultado tipo, bool modifico_pc, uint32_t direccion_fisica, uint32_t tamanio);
void resultado_execute_destroy(t_resultado_execute *resultado);

#endif