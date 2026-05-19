/* example include:
#include <conexiones/servidor.h>
*/
//incluir ruta aqui
#include <tads/handshake.h>

//desarrollar funciones aqui

// Devuelve memoria que luego tendra que ser liberada con handshake_destroy
t_handshake *handshake_create(t_codigo_modulo codigo_modulo) {
  t_handshake *handshake = malloc(sizeof(t_handshake));
  handshake->codigo_modulo = codigo_modulo;
  return handshake;
}

void handshake_destroy(t_handshake *handshake) {
  free(handshake);
}

// Devuelve memoria que luego tendra que ser liberada con buffer_destroy
t_buffer *handshake_serializar(t_handshake *handshake) {
  t_buffer *buffer = buffer_create(sizeof(t_codigo_modulo)); 
  buffer_add(buffer, &handshake->codigo_modulo, sizeof(t_codigo_modulo));
  return buffer;
}

// Devuelve memoria que luego tendra que ser liberada con handshake_destroy
t_handshake *handshake_deserializar(t_buffer *buffer) {
  t_codigo_modulo cod_mod
  buffer_read(buffer, &cod_mod, siezeof(t_codigo_modulo));
  return handshake_create(cod_mod);
}