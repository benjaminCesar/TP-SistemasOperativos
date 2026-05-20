/* example include:
#include <conexiones/servidor.h>
*/
//incluir ruta aqui
#include <tads/paquete.h>
#include <string.h>    // memcpy
#include <sys/socket.h> // send, recv

// Crea un paquete con un codigo de operacion y un buffer previamente serializado
// Si el codigo_operacion es PAQUETE el buffer deberá ser previamente creado con buffer_create
// Devuelve memoria que luego tendra que ser liberada con paquete_destroy
t_paquete *paquete_create(t_codigo_operacion codigo_operacion, t_buffer *buffer) {
  t_paquete* paquete = malloc(sizeof(t_paquete));
  paquete->codigo_operacion = codigo_operacion;
  paquete->buffer = buffer;
  return paquete;
}

void paquete_destroy(t_paquete *paquete) {
  buffer_destroy(paquete->buffer);
  free(paquete);
}

int paquete_send(t_paquete *paquete, int socket) {
  uint32_t size = paquete->buffer->size + sizeof(t_codigo_operacion) + sizeof(uint32_t);
  // stream temporal para agregar lo que se desea enviar
  void* a_enviar = paquete_serializar(paquete, size);
  int err = send(socket, a_enviar, size, 0);
  free(a_enviar);
  return err;
}

// Devuelve memoria que luego tendra que ser liberada con paquete_destroy
t_paquete* paquete_recv(int socket) {
  t_paquete* paquete = malloc(sizeof(t_paquete));
  uint32_t buffer_size;

  // Primero recibimos el codigo de operacion
  recv(socket, &(paquete->codigo_operacion), sizeof(t_codigo_operacion), 0);

  // Después ya podemos recibir el buffer. Primero su tamaño para crear el buffer y luego su contenido
  recv(socket, &(buffer_size), sizeof(uint32_t), 0);
  paquete->buffer = buffer_create(buffer_size);
  recv(socket, paquete->buffer->stream, paquete->buffer->size, 0);

  return paquete;
}

/* ------------------------------------------------------------------ */

// Se utiliza en paquete_enviar. Genera el void* para el send
void *paquete_serializar(t_paquete *paquete, uint32_t size) {
  uint32_t offset = 0;
  void *stream = malloc(size);

  // Agregamos el codigo operacion
  memcpy(stream + offset, &(paquete->codigo_operacion), sizeof(t_codigo_operacion));
  offset += sizeof(t_codigo_operacion);
  // Agregamos el size del stream del buffer
  memcpy(stream + offset, &(paquete->buffer->size), sizeof(uint32_t));
  offset += sizeof(uint32_t);
  // Agregamos el stream (contenido) del buffer
  memcpy(stream + offset, paquete->buffer->stream, paquete->buffer->size);
  
  return stream;
}

// Se utiliza si el codigo_operacion es PAQUETE y en el cliente los elementos agregados al paquete se agregaron con la funcion paquete_add. Devuelve memoria que debe ser liberada con list_destroy
t_list *paquete_deserializar(t_buffer *buffer) {
  uint32_t offset = 0;
  t_list *valores = list_create();
  uint32_t tamanio;
  
  while(offset < buffer->size) {
    memcpy(&tamanio, buffer + buffer->offset, sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);
    char* valor = malloc(tamanio);
    memcpy(valor, buffer + buffer->offset, tamanio);
    buffer->offset += tamanio;
    list_add(valores, valor);
  }
  return valores;
}

// Utilizar cuando el codigo_operacion sea PAQUETE
void paquete_add(t_paquete* paquete, void* valor, uint32_t tamanio) {
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(uint32_t));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(uint32_t));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(uint32_t), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(uint32_t);
}