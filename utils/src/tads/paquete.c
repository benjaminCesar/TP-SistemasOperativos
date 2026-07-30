/* example include:
#include <conexiones/servidor.h>
*/
//incluir ruta aqui
#include <tads/paquete.h>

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
  if (paquete == NULL) return;
  buffer_destroy(paquete->buffer);
  free(paquete);
}

// Retorna bytes enviados, -1 en error, 0 si se cerró la conexión
int paquete_send(t_paquete *paquete, int socket) {
  uint32_t total = paquete->buffer->size + sizeof(t_codigo_operacion) + sizeof(uint32_t);
  void *a_enviar = paquete_serializar(paquete, total); // stream temporal para agregar lo que se desea enviar
    
  int resultado = send_all(socket, a_enviar, total); // Retorna bytes enviados, -1 en error, 0 si se cerró la conexión
  free(a_enviar);
    
  return resultado; // El caller debe decidir en caso de error.
}

// Devuelve memoria que luego tendra que ser liberada con paquete_destroy
// Retorna el paquete, o NULL si hubo error o el cliente se desconectó
t_paquete *paquete_recv(int socket) {
  t_paquete *paquete = malloc(sizeof(t_paquete));
  uint32_t buffer_size;

  // Primero recibimos el codigo de operacion
  if (recv_all(socket, &paquete->codigo_operacion, sizeof(t_codigo_operacion)) <= 0) {
    free(paquete);
    return NULL;
  }
  
  // Después ya podemos recibir el buffer. 
  // Primero su tamaño para crear el buffer
  if (recv_all(socket, &buffer_size, sizeof(uint32_t)) <= 0) {
    free(paquete);
    return NULL;
  }

  // se crea el buffer
  paquete->buffer = buffer_create(buffer_size);

  // y luego su contenido. Un paquete con buffer vacío es válido; en ese
  // caso no hay bytes adicionales que recibir.
  if (buffer_size > 0 &&
      recv_all(socket, paquete->buffer->stream, buffer_size) <= 0) { // Retorna bytes recibidos, -1 en error, 0 si se cerró la conexión
    buffer_destroy(paquete->buffer);
    free(paquete);
    return NULL;
  }

  return paquete; // El caller debe decidir en caso de error para el cual se retorna NULL
}

// Devuelve memoria que luego tendra que ser liberada con paquete_destroy, en el parametro t_paquete
// Retorna el ESTADO si hubo error o el cliente se desconectó.
t_recv_status paquete_recv_con_status(int socket, t_paquete **out) {
  t_paquete *paquete = malloc(sizeof(t_paquete));
  uint32_t buffer_size;

  // Primero recibimos el codigo de operacion
  int resultado = recv_all(socket, &paquete->codigo_operacion, sizeof(t_codigo_operacion)); // Retorna bytes recibidos, -1 en error, 0 si se cerró la conexión
  if (resultado == 0) { free(paquete); *out = NULL; return RECV_DESCONEXION; }
  if (resultado == -1) { free(paquete); *out = NULL; return RECV_ERROR; }
  
  // Después ya podemos recibir el buffer. 
  // Primero su tamaño para crear el buffer
  resultado = recv_all(socket, &buffer_size, sizeof(uint32_t)); // Retorna bytes recibidos, -1 en error, 0 si se cerró la conexión
  if (resultado == 0) { free(paquete); *out = NULL; return RECV_DESCONEXION; }
  if (resultado == -1) { free(paquete); *out = NULL; return RECV_ERROR; }

  // se crea el buffer
  paquete->buffer = buffer_create(buffer_size);

  // y luego su contenido. Un buffer de tamaño cero no implica una
  // desconexión: simplemente no requiere un tercer recv.
  if (buffer_size > 0) {
    resultado = recv_all(socket, paquete->buffer->stream, buffer_size); // Retorna bytes recibidos, -1 en error, 0 si se cerró la conexión
    if (resultado == 0) { buffer_destroy(paquete->buffer); free(paquete); *out = NULL; return RECV_DESCONEXION; }
    if (resultado == -1) { buffer_destroy(paquete->buffer); free(paquete); *out = NULL; return RECV_ERROR; }
  }

  *out = paquete;
  return RECV_OK; // El caller debe decidir en caso de error para el cual se retorna un ESTADO
}



/* ------------------------------------------------------------------ */

// Se utiliza en paquete_enviar. Genera el void* para el send
void *paquete_serializar(t_paquete *paquete, uint32_t size) {
  void *stream = malloc(size);
  int offset = 0;

  // Agregamos el codigo operacion
  memcpy((char*) stream + offset, &(paquete->codigo_operacion), sizeof(t_codigo_operacion));
  offset += sizeof(t_codigo_operacion);
  // Agregamos el size del stream del buffer
  memcpy((char*) stream + offset, &(paquete->buffer->size), sizeof(uint32_t));
  offset += sizeof(uint32_t);
  // Agregamos el stream (contenido) del buffer. Para tamaño cero el
  // stream interno puede ser NULL y no debe pasarse a memcpy.
  if (paquete->buffer->size > 0)
    memcpy((char*) stream + offset, paquete->buffer->stream, paquete->buffer->size);
  
  return stream;
}

// Se utiliza si el codigo_operacion es PAQUETE y en el cliente los elementos agregados al paquete se agregaron con la funcion paquete_add. Devuelve memoria que debe ser liberada con list_destroy
t_list *paquete_deserializar(t_buffer *buffer) {
  t_list *valores = list_create();
  uint32_t tamanio;
  
  while(buffer->offset < buffer->size) {
    memcpy(&tamanio, (char*) buffer->stream + buffer->offset, sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);
    char* valor = tamanio > 0 ? malloc(tamanio) : NULL;
    if (tamanio > 0)
      memcpy(valor, (char*) buffer->stream + buffer->offset, tamanio);
    buffer->offset += tamanio;
    list_add(valores, valor);
  }
  return valores;
}

// Utilizar cuando el codigo_operacion sea PAQUETE
void paquete_add(t_paquete* paquete, void* valor, uint32_t tamanio) {
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(uint32_t));

	memcpy((char*) paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(uint32_t));
	if (tamanio > 0)
		memcpy((char*) paquete->buffer->stream + paquete->buffer->size + sizeof(uint32_t), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(uint32_t);
}