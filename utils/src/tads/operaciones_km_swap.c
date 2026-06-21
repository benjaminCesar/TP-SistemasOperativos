#include "operaciones_km_swap.h"

static bool buffer_tiene_espacio(const t_buffer* buffer, uint32_t desplazamiento, uint32_t cantidad) {
    if (buffer == NULL || buffer->stream == NULL) {
        return false;
    }

    return desplazamiento <= buffer->size && cantidad <= buffer->size - desplazamiento;
}


// REGISTRO DE SWAP

t_registrar_swap* registrar_swap_create(uint32_t tamanio_total, uint32_t tamanio_bloque) {
    t_registrar_swap* registro = malloc(sizeof(t_registrar_swap));

    if (registro == NULL) {
        return NULL;
    }

    registro->tamanio_total = tamanio_total;
    registro->tamanio_bloque = tamanio_bloque;

    return registro;
}

t_buffer* registrar_swap_serializar(const t_registrar_swap* registro) {
    if (registro == NULL) {
        return NULL;
    }

    t_buffer* buffer = buffer_create(sizeof(uint32_t) * 2);

    if (buffer == NULL) {
        return NULL;
    }

    uint32_t desplazamiento = 0;

    memcpy((char*) buffer->stream + desplazamiento, &registro->tamanio_total, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy((char*) buffer->stream + desplazamiento, &registro->tamanio_bloque, sizeof(uint32_t));

    return buffer;
}

t_registrar_swap* registrar_swap_deserializar(t_buffer* buffer) {
    if (buffer == NULL ||
        buffer->size != sizeof(uint32_t) * 2 ||
        buffer->stream == NULL) {
        return NULL;
    }

    t_registrar_swap* registro = malloc(sizeof(t_registrar_swap));

    if (registro == NULL) {
        return NULL;
    }

    uint32_t desplazamiento = 0;

    memcpy(&registro->tamanio_total, (char*) buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&registro->tamanio_bloque, (char*) buffer->stream + desplazamiento, sizeof(uint32_t));

    return registro;
}

void registrar_swap_destroy(t_registrar_swap* registro) {
    free(registro);
}


// LECTURA DE BLOQUE

t_leer_bloque_swap* leer_bloque_swap_create(uint32_t numero_bloque) {
    t_leer_bloque_swap* operacion = malloc(sizeof(t_leer_bloque_swap));

    if (operacion == NULL) {
        return NULL;
    }

    operacion->numero_bloque = numero_bloque;

    return operacion;
}

t_buffer* leer_bloque_swap_serializar(const t_leer_bloque_swap* operacion) {
    if (operacion == NULL) {
        return NULL;
    }

    t_buffer* buffer = buffer_create(sizeof(uint32_t));

    if (buffer == NULL) {
        return NULL;
    }

    memcpy(buffer->stream, &operacion->numero_bloque, sizeof(uint32_t));

    return buffer;
}

t_leer_bloque_swap* leer_bloque_swap_deserializar(t_buffer* buffer) {
    if (buffer == NULL ||
        buffer->size != sizeof(uint32_t) ||
        buffer->stream == NULL) {
        return NULL;
    }

    t_leer_bloque_swap* operacion = malloc(sizeof(t_leer_bloque_swap));

    if (operacion == NULL) {
        return NULL;
    }

    memcpy(&operacion->numero_bloque, buffer->stream, sizeof(uint32_t));

    return operacion;
}

void leer_bloque_swap_destroy(t_leer_bloque_swap* operacion) {
    free(operacion);
}


// ESCRITURA DE BLOQUE

t_escribir_bloque_swap* escribir_bloque_swap_create(uint32_t numero_bloque, uint32_t tamanio, const void* datos) {
    if (tamanio > 0 && datos == NULL) {
        return NULL;
    }

    t_escribir_bloque_swap* operacion = malloc(sizeof(t_escribir_bloque_swap));

    if (operacion == NULL) {
        return NULL;
    }

    operacion->numero_bloque = numero_bloque;
    operacion->tamanio = tamanio;
    operacion->datos = NULL;

    if (tamanio > 0) {
        operacion->datos = malloc(tamanio);

        if (operacion->datos == NULL) {
            free(operacion);
            return NULL;
        }

        memcpy(operacion->datos, datos, tamanio);
    }

    return operacion;
}

t_buffer* escribir_bloque_swap_serializar(const t_escribir_bloque_swap* operacion) {
    if (operacion == NULL ||
        (operacion->tamanio > 0 && operacion->datos == NULL)) {
        return NULL;
    }

    uint32_t tamanio_buffer = sizeof(uint32_t) +
                              sizeof(uint32_t) +
                              operacion->tamanio;

    t_buffer* buffer = buffer_create(tamanio_buffer);

    if (buffer == NULL) {
        return NULL;
    }

    uint32_t desplazamiento = 0;

    memcpy((char*) buffer->stream + desplazamiento, &operacion->numero_bloque, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy((char*) buffer->stream + desplazamiento, &operacion->tamanio, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    if (operacion->tamanio > 0) {
        memcpy((char*) buffer->stream + desplazamiento, operacion->datos, operacion->tamanio);
    }

    return buffer;
}

t_escribir_bloque_swap* escribir_bloque_swap_deserializar(t_buffer* buffer) {
    if (buffer == NULL ||
        buffer->stream == NULL ||
        buffer->size < sizeof(uint32_t) * 2) {
        return NULL;
    }

    uint32_t desplazamiento = 0;
    uint32_t numero_bloque = 0;
    uint32_t tamanio = 0;

    if (!buffer_tiene_espacio(buffer, desplazamiento, sizeof(uint32_t))) {
        return NULL;
    }

    memcpy(&numero_bloque, (char*) buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    if (!buffer_tiene_espacio(buffer, desplazamiento, sizeof(uint32_t))) {
        return NULL;
    }

    memcpy(&tamanio, (char*) buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    if (!buffer_tiene_espacio(buffer, desplazamiento, tamanio)) {
        return NULL;
    }

    if (desplazamiento + tamanio != buffer->size) {
        return NULL;
    }

    const void* datos = tamanio > 0
        ? (char*) buffer->stream + desplazamiento
        : NULL;

    return escribir_bloque_swap_create(numero_bloque, tamanio, datos);
}

void escribir_bloque_swap_destroy(t_escribir_bloque_swap* operacion) {
    if (operacion == NULL) {
        return;
    }

    free(operacion->datos);
    free(operacion);
}


// RESPUESTA DE SWAP

t_respuesta_swap* respuesta_swap_create(bool exitoso, uint32_t tamanio, const void* datos) {
    if (tamanio > 0 && datos == NULL) {
        return NULL;
    }

    t_respuesta_swap* respuesta = malloc(sizeof(t_respuesta_swap));

    if (respuesta == NULL) {
        return NULL;
    }

    respuesta->exitoso = exitoso;
    respuesta->tamanio = tamanio;
    respuesta->datos = NULL;

    if (tamanio > 0) {
        respuesta->datos = malloc(tamanio);

        if (respuesta->datos == NULL) {
            free(respuesta);
            return NULL;
        }

        memcpy(respuesta->datos, datos, tamanio);
    }

    return respuesta;
}

t_buffer* respuesta_swap_serializar(const t_respuesta_swap* respuesta) {
    if (respuesta == NULL ||
        (respuesta->tamanio > 0 && respuesta->datos == NULL)) {
        return NULL;
    }

    uint32_t tamanio_buffer = sizeof(uint8_t) +
                              sizeof(uint32_t) +
                              respuesta->tamanio;

    t_buffer* buffer = buffer_create(tamanio_buffer);

    if (buffer == NULL) {
        return NULL;
    }

    uint32_t desplazamiento = 0;
    uint8_t exitoso = respuesta->exitoso ? 1 : 0;

    memcpy((char*) buffer->stream + desplazamiento, &exitoso, sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);

    memcpy((char*) buffer->stream + desplazamiento, &respuesta->tamanio, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    if (respuesta->tamanio > 0) {
        memcpy((char*) buffer->stream + desplazamiento, respuesta->datos, respuesta->tamanio);
    }

    return buffer;
}

t_respuesta_swap* respuesta_swap_deserializar(t_buffer* buffer) {
    if (buffer == NULL ||
        buffer->stream == NULL ||
        buffer->size < sizeof(uint8_t) + sizeof(uint32_t)) {
        return NULL;
    }

    uint32_t desplazamiento = 0;
    uint8_t exitoso = 0;
    uint32_t tamanio = 0;

    if (!buffer_tiene_espacio(buffer, desplazamiento, sizeof(uint8_t))) {
        return NULL;
    }

    memcpy(&exitoso, (char*) buffer->stream + desplazamiento, sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);

    if (!buffer_tiene_espacio(buffer, desplazamiento, sizeof(uint32_t))) {
        return NULL;
    }

    memcpy(&tamanio, (char*) buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    if (!buffer_tiene_espacio(buffer, desplazamiento, tamanio)) {
        return NULL;
    }

    if (desplazamiento + tamanio != buffer->size) {
        return NULL;
    }

    const void* datos = tamanio > 0
        ? (char*) buffer->stream + desplazamiento
        : NULL;

    return respuesta_swap_create(exitoso != 0, tamanio, datos);
}

void respuesta_swap_destroy(t_respuesta_swap* respuesta) {
    if (respuesta == NULL) {
        return;
    }

    free(respuesta->datos);
    free(respuesta);
}
