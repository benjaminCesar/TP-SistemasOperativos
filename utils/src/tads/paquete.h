/* example def:
#ifndef CONEXIONES_SERVIDOR_H_
#define CONEXIONES_SERVIDOR_H_
*/
#ifndef TADS_PAQUETE_H_
#define TADS_PAQUETE_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "tads/buffer.h"
#include "./utils/paquete_helpers.h"
#include "commons/collections/list.h"

// escribir definiciones aqui
//desarrollar funciones aqui

typedef enum {
  PAQUETE,
  HANDSHAKE,
  PID,
  INTERRUPCION,

  SYSCALL,

  //CPU-KM
  REGISTRAR_CPU,
  PETICION_INSTRUCCION,
  // Pertenecen al mismo TAD, pero se diferencian por el codigo de operacion
  PETICION_CONTEXTO,
  GUARDAR_CONTEXTO,

  //KM-CPU
  INSTRUCCION_A_INTERPRETAR,
  CONTEXTO_EJECUCION,
  MEMORY_STICK_ALTA,
  MEMORY_STICK_BAJA,

  //
  IO_SLEEP_REQUEST,
  IO_STDIN_REQUEST,
  IO_STDOUT_REQUEST,

  //
  IO_STDIN_RESPONSE,
  IO_FIN_RESPONSE,

  //KS-KM
  INICIAR_PROCESO,
  LEER_MEMORIA,
  ESCRIBIR_MEMORIA,
  ESPACIO_LIBRE,
  CREAR_SEGMENTO,
  INICIAR_COMPACTACION,
  ELIMINAR_SEGMENTO,
  SUSPENDER_PROCESO,
  DESSUSPENDER_PROCESO,
  FINALIZAR_PROCESO,

  //KM-KS
  MEMORIA_AMPLIADA,
  MEMORIA_CORRUPTA,
  MEMORIA_OK,
  MEMORIA_ERROR,
  COMPACTAR,
  COMPACTACION_HECHA,
  SEGMENTATION_FAULT,

  //MS-CPU
  MS_REQUEST_LECTURA,
  MS_RESPONSE_LECTURA,
  MS_REQUEST_ESCRITURA,
  MS_RESPONSE_ESCRITURA,
  //MS-KM
  REGISTRAR_STICK,
  LEER_STICK,
  ESCRIBIR_STICK,

  //SWAP-KM
  REGISTRAR_SWAP,
  RESPUESTA_SWAP,

  //KM-SWAP
  LEER_BLOQUE_SWAP,
  ESCRIBIR_BLOQUE_SWAP,

  //IO-KS: identificación de la interfaz luego del HANDSHAKE
  REGISTRAR_IO,

  // ... otros códigos que vayamos agregando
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