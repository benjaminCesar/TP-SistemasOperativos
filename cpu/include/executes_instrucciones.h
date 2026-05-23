#ifndef EXECUTES_INSTRUCCIONES_H_
#define EXECUTES_INSTRUCCIONES_H_

#include "globals.h"

void execute_noop(t_instruccion* instruccion);

void execute_set(t_instruccion* instruccion);

void execute_mov_in(t_instruccion* instruccion);

void execute_mov_out(t_instruccion* instruccion);

void execute_sum(t_instruccion* instruccion);

void execute_sub(t_instruccion* instruccion);

void execute_jnz(t_instruccion* instruccion);

void execute_copy_mem(t_instruccion* instruccion);

void execute_mutex_create(t_instruccion* instruccion);

void execute_mutex_lock(t_instruccion* instruccion);

void execute_mutex_unlock(t_instruccion* instruccion);

void execute_mem_alloc(t_instruccion* instruccion);

void execute_mem_free(t_instruccion* instruccion);

void execute_sleep(t_instruccion* instruccion);

void execute_stdout(t_instruccion* instruccion);

void execute_stdin(t_instruccion* instruccion);

void execute_init_proc(t_instruccion* instruccion);

void execute_exit(t_instruccion* instruccion);

void enviar_syscall_a_kernel(t_instruccion* instruccion);

#endif