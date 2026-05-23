/* example def:
#ifndef CONEXIONES_SERVIDOR_H_
#define CONEXIONES_SERVIDOR_H_
*/
#ifndef TADS_PAQUETE_H_
#define TADS_PAQUETE_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <sys/socket.h>
#include "tads/buffer.h"
#include "./utils/paquete_helpers.h"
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
  LEER_MEMORIA, //STDOUT
  ESCRIBIR_MEMORIA, //STDIN
  ESPACIO_LIBRE, //MEM_ALLOC antes de crear segmento
  CREAR_SEGMENTO, //MEM_ALLOC
  FINALIZAR_PROCESO,

  //CPU-MEMORY
  PETICION_INSTRUCCION,
  PETICION_CONTEXTO,
  GUARDAR_CONTEXTO,

  //MEMORY-CPU
  RECEPCION_INSTRUCCION,
  NOT_INSTRUCCIONES,
  RECEPCION_CONTEXTO,
  NOT_CONTEXTO,
  //MEMORIA_OK

} t_codigo_operacion;

typedef enum {
    RECV_OK,
    RECV_DESCONEXION,
    RECV_ERROR
} t_recv_status;

typedef struct {
    t_codigo_operacion codigo_operacion;
    t_buffer* buffer;
} t_paquete;

t_paquete *paquete_create(t_codigo_operacion codigo_operacion, t_buffer *buffer);
void paquete_destroy(t_paquete *paquete);
int paquete_send(t_paquete *paquete, int socket);
t_paquete *paquete_recv(int socket);
t_recv_status paquete_recv_con_status(int socket, t_paquete **out);

// Para uso del codigo_operacion PAQUETE
void *paquete_serializar(t_paquete *paquete, uint32_t size);
t_list *paquete_deserializar(t_buffer *buffer);
void paquete_add(t_paquete* paquete, void* valor, uint32_t tamanio);

#endif

/*
Ejemplo uso en caller de paquete_recv:

  t_paquete *paquete;
  switch (paquete_recv(socket_cliente, &paquete)) {
      case RECV_OK:
          // procesar paquete
          break;
      case RECV_DESCONEXION:
          log_info(logger, "Cliente desconectado");
          break;
      case RECV_ERROR:
          log_error(logger, "Error: %s", strerror(errno));
          break;
  }

*/