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
  buffer->stream = buffer->size > 0 ? malloc(buffer->size) : NULL;

  return buffer;
}

// Libera la memoria asociada al buffer
void buffer_destroy(t_buffer *buffer) {
  if (buffer == NULL) return;
  free(buffer->stream);
  free(buffer);  
}

// Agrega un stream al buffer en la posición actual y avanza el offset
void buffer_add(t_buffer *buffer, void *data, uint32_t size) {
    if (size == 0) return;
    if (buffer == NULL || buffer->stream == NULL || data == NULL) return;
    memcpy((char*) buffer->stream + buffer->offset, data, size);
    buffer->offset += size;
}

// Guarda size bytes del principio del buffer en la dirección data y avanza el offset
void buffer_read(t_buffer *buffer, void *data, uint32_t size) {
    if (size == 0) return;
    if (buffer == NULL || buffer->stream == NULL || data == NULL) return;
    memcpy(data, (char*) buffer->stream + buffer->offset, size);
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

// Agrega string al buffer con un uint32_t adelante indicando su longitud, incluyendo el terminador '\0'
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string) {
  // length debe ser strlen(string), el byte adicional para '\0' se transmite automáticamente
  buffer_add_uint32(buffer, length + 1);
  memcpy((char*) buffer->stream + buffer->offset, string, length + 1);
  buffer->offset += length + 1;
}

// Lee un string y su longitud del buffer y avanza el offset
char *buffer_read_string(t_buffer *buffer, uint32_t *length) {
    uint32_t size_with_terminator = buffer_read_uint32(buffer);
    *length = size_with_terminator - 1;
    char *string = malloc(size_with_terminator);
    memcpy(string, (char*) buffer->stream + buffer->offset, size_with_terminator);
    buffer->offset += size_with_terminator;
    return string;
}