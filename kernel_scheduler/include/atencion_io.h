#ifndef KS_ATENCION_IO_H_
#define KS_ATENCION_IO_H_

#include "globals.h"

void atender_io(int fd_io);

/* Bloquea al proceso y registra la operación pendiente. Si la interfaz ya
 * está conectada, el pedido se despacha inmediatamente; de lo contrario
 * queda en BLOCK hasta que dicha interfaz se registre. */
bool solicitar_io(t_process* proceso, t_tipo_interfaz_io tipo,
                  uint32_t direccion_logica, uint32_t tamanio_o_tiempo);

/* Se utiliza al conectar o reconectar una interfaz para enviar los pedidos
 * que quedaron esperando en BLOCK. */
void despachar_ios_pendientes(t_tipo_interfaz_io tipo);

#endif
