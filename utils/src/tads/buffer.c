/* example include:
#include <conexiones/servidor.h>
*/
//incluir ruta aqui
#include <tads/buffer.h>

//desarrollar funciones aqui

// Crea un buffer vacío de tamaño size y offset 0
// Devuelve memoria que luego tendra que ser liberada con buffer_destroy
t_buffer *buffer_create(uint32_t size) {
  t_buffer* buffer = malloc(sizeof(t_buffer));
  
  buffer->size = size;
  buffer->offset = 0;
  buffer->stream = malloc(buffer->size);

  return buffer;
}

// Libera la memoria asociada al buffer
void buffer_destroy(t_buffer *buffer) {
  free(buffer->stream);
  free(buffer);  
}

// Agrega un stream al buffer en la posición actual y avanza el offset
void buffer_add(t_buffer *buffer, void *data, uint32_t size) {
    memcpy(buffer->stream + buffer->offset, data, size);
    buffer->offset += size;
}

// Guarda size bytes del principio del buffer en la dirección data y avanza el offset
void buffer_read(t_buffer *buffer, void *data, uint32_t size) {
    memcpy(data, buffer->stream + buffer->offset, size);
    buffer->offset += size;
}

// Agrega un uint32_t al buffer
void buffer_add_uint32(t_buffer *buffer, uint32_t data) {
  buffer_add(buffer, &data, sizeof(uint32_t));
}

// Lee un uint32_t del buffer y avanza el offset
uint32_t buffer_read_uint32(t_buffer *buffer) {
  uint32_t data;
  buffer_read(buffer, &data, sizeof(uint32_t));
  return data;
}

// Agrega un uint8_t al buffer
void buffer_add_uint8(t_buffer *buffer, uint8_t data) {
  buffer_add(buffer, &data, sizeof(uint8_t));
}

// Lee un uint8_t del buffer y avanza el offset
uint8_t buffer_read_uint8(t_buffer *buffer) {
  uint8_t data;
  buffer_read(buffer, &data, sizeof(uint8_t));
  return data;
}

// Agrega string al buffer con un uint32_t adelante indicando su longitud
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string) {
  buffer_add_uint32(buffer, length);
  memcpy(buffer->stream + buffer->offset, string, length);
  buffer->offset += length;
}

// Lee un string y su longitud del buffer y avanza el offset
char *buffer_read_string(t_buffer *buffer, uint32_t *length) {
    *length = buffer_read_uint32(buffer);
    char *string = malloc(*length);
    memcpy(string, buffer->stream + buffer->offset, *length);
    buffer->offset += *length;
    return string;
}