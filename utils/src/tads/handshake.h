/* example def:
#ifndef CONEXIONES_SERVIDOR_H_
#define CONEXIONES_SERVIDOR_H_
*/
#ifndef TADS_HANDSAHKE_H_
#define TADS_HANDSAHKE_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include "tads/buffer.h"

// escribir definiciones aqui
typedef enum {
  CPU,
  IO,
  KERNEL_SCHEDULER,
  KERNEL_MEMORY,
  MEMORY_STICK,
  SWAP
} t_codigo_modulo;

typedef struct {
  t_codigo_modulo codigo_modulo;
} t_handshake;

t_handshake *handshake_create(t_codigo_modulo codigo_modulo);
void handshake_destroy(t_handshake *handshake);
t_buffer *handshake_serializar(t_handshake *handshake);
t_handshake *handshake_deserializar(t_buffer *buffer);

#endif