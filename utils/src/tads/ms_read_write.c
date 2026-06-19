#include <tads/ms_read_write.h>

/* REQUEST READ */

ms_request_read* request_read_create(uint32_t direccion_fisica_local, uint32_t tamanio_a_leer_local){
    ms_request_read *req = malloc(sizeof(ms_request_read));
    req->direccion_fisica_local = direccion_fisica_local;
    req->tamanio_a_leer_local = tamanio_a_leer_local;
    return req;
}

ms_request_read* request_read_deserializar(t_buffer* buffer) {
    uint32_t direccion_fisica_local = buffer_read_uint32(buffer);
    uint32_t tamanio_a_leer_local = buffer_read_uint32(buffer);
    return request_read_create(direccion_fisica_local, tamanio_a_leer_local);
}

t_buffer* request_read_serializar(ms_request_read* request) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t) * 2);
    buffer_add_uint32(buffer, request->direccion_fisica_local);
    buffer_add_uint32(buffer, request->tamanio_a_leer_local);
    return buffer;
}

void request_read_destroy(ms_request_read* request) {
    free(request);
}


/* RESPONSE READ */

ms_response_read* response_read_create(char* datos_leidos){
    ms_response_read *res = malloc(sizeof(ms_response_read));
    res->datos_leidos = strdup(datos_leidos);
    return res;
}

ms_response_read* response_read_deserializar(t_buffer* buffer){
    uint32_t length;
    char* datos_leidos = buffer_read_string(buffer, &length);
    ms_response_read* res = response_read_create(datos_leidos);
    free(datos_leidos);
    return res;
}

t_buffer* response_read_serializar(ms_response_read* response){
    t_buffer* buffer = buffer_create(sizeof(uint32_t) + strlen(response->datos_leidos) + 1);
    buffer_add_string(buffer, strlen(response->datos_leidos), response->datos_leidos);
    return buffer;
}

void response_read_destroy(ms_response_read* response){
    free(response->datos_leidos);
    free(response);
}


/* REQUEST WRITE */

ms_request_write* request_write_create(uint32_t direccion_fisica_local, char* datos_a_escribir){
    ms_request_write *req = malloc(sizeof(ms_request_write));
    req->direccion_fisica_local = direccion_fisica_local;
    req->datos_a_escribir = strdup(datos_a_escribir);
    return req;
}

ms_request_write* request_write_deserializar(t_buffer* buffer) {
    uint32_t direccion_fisica_local = buffer_read_uint32(buffer);
    uint32_t length;
    char* datos_a_escribir = buffer_read_string(buffer, &length);
    ms_request_write* req = request_write_create(direccion_fisica_local, datos_a_escribir);
    free(datos_a_escribir);
    return req;
}

t_buffer* request_write_serializar(ms_request_write* request) {
    uint32_t tam = strlen(request->datos_a_escribir);
    t_buffer* buffer = buffer_create(sizeof(uint32_t) * 2 + tam + 1);
    buffer_add_uint32(buffer, request->direccion_fisica_local);
    buffer_add_string(buffer, tam, request->datos_a_escribir);
    return buffer;
}
 
void request_write_destroy(ms_request_write* request) {
    free(request->datos_a_escribir);
    free(request);
}

/* RESPONSE WRITE */
  
// 0 si se escribió correctamente, -1 si hubo error
ms_response_write* response_write_create(uint32_t resultado){
    ms_response_write *res = malloc(sizeof(ms_response_write));
    res->resultado = resultado;
    return res;
}

// 0 si se escribió correctamente, -1 si hubo error
ms_response_write* response_write_deserializar(t_buffer* buffer) {
    uint32_t resultado = buffer_read_uint32(buffer);
    return response_write_create(resultado);
}
   
t_buffer* response_write_serializar(ms_response_write* response) {
    t_buffer* buffer = buffer_create(sizeof(uint32_t));
    buffer_add_uint32(buffer, response->resultado);
    return buffer;
}
 
void response_write_destroy(ms_response_write* response) {
    free(response);
}

