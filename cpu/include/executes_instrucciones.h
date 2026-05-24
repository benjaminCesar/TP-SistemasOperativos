#ifndef EXECUTES_INSTRUCCIONES_H_
#define EXECUTES_INSTRUCCIONES_H_

#include "globals.h"
#include "tads_locales/resultado_execute.h"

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

#endif