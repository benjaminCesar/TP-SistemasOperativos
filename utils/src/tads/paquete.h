/* example def:
#ifndef CONEXIONES_SERVIDOR_H_
#define CONEXIONES_SERVIDOR_H_
*/
#ifndef TADS_PAQUETE_H_
#define TADS_PAQUETE_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include "tads/buffer.h"
#include "commons/collections/list.h"

// escribir definiciones aqui
//desarrollar funciones aqui
typedef enum {
  PAQUETE,
  HANDSHAKE,

  //MEMORY-SCHEDULER
  MEMORIA_OK,
  MEMORIA_ERROR,
  MEMORIA_AMPLIADA,
  MEMORIA_CORRUPTA,

  //SCHEDULER-MEMORY
  INICIAR_PROCESO,
  FINALIZAR_PROCESO,

  //CPU-MEMORY
  PETICION_INSTRUCCION,
  ESPACIO_LIBRE,
  LEER_MEMORIA,
  ESCRIBIR_MEMORIA,

  //MEMORY-CPU
  RECEPCION_INSTRUCCION,
  NOT_INSTRUCCIONES,
  //MEMORIA_OK

} t_codigo_operacion;

typedef struct {
    t_codigo_operacion codigo_operacion;
    t_buffer* buffer;
} t_paquete;

t_paquete *paquete_create(t_codigo_operacion codigo_operacion, t_buffer *buffer);
void paquete_destroy(t_paquete *paquete);
int paquete_send(t_paquete *paquete, int socket);
t_paquete* paquete_recv(int socket);

// Para uso del codigo_operacion PAQUETE
void *paquete_serializar(t_paquete *paquete, uint32_t size);
t_list *paquete_deserializar(t_buffer *buffer);
void paquete_add(t_paquete* paquete, void* valor, uint32_t tamanio);

#endif