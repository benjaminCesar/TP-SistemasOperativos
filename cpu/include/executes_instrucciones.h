#ifndef EXECUTES_INSTRUCCIONES_H_
#define EXECUTES_INSTRUCCIONES_H_

#include "tads_locales/mmu.h"

t_resultado_execute* execute_noop(t_instruccion* instruccion);

t_resultado_execute* execute_set(t_instruccion* instruccion);

t_resultado_execute* execute_mov_in(t_instruccion* instruccion);

t_resultado_execute* execute_mov_out(t_instruccion* instruccion);

t_resultado_execute* execute_sum(t_instruccion* instruccion);

t_resultado_execute* execute_sub(t_instruccion* instruccion);

t_resultado_execute* execute_jnz(t_instruccion* instruccion);

t_resultado_execute* execute_copy_mem(t_instruccion* instruccion);

t_resultado_execute* execute_mutex_create(t_instruccion* instruccion);

t_resultado_execute* execute_mutex_lock(t_instruccion* instruccion);

t_resultado_execute* execute_mutex_unlock(t_instruccion* instruccion);

t_resultado_execute* execute_mem_alloc(t_instruccion* instruccion);

t_resultado_execute* execute_mem_free(t_instruccion* instruccion);

t_resultado_execute* execute_sleep(t_instruccion* instruccion);

t_resultado_execute* execute_stdout(t_instruccion* instruccion);

t_resultado_execute* execute_stdin(t_instruccion* instruccion);

t_resultado_execute* execute_init_proc(t_instruccion* instruccion);

t_resultado_execute* execute_exit(t_instruccion* instruccion);


// EXTRAS (Lecturas y Escrituras)

bool leer_bytes_en_ms(uint32_t pid, uint32_t direccion_fisica, void* destino, uint32_t tamanio);
bool escribir_bytes_en_ms(uint32_t pid, uint32_t direccion_fisica, const void* origen, uint32_t tamanio);
uint32_t leer_en_ms(uint32_t pid, uint32_t direccion_fisica, uint32_t tamanio_a_leer);
bool escribir_en_ms(uint32_t pid, uint32_t direccion_fisica, uint32_t dato_a_escribir, uint32_t tamanio_a_escribir);

#endif