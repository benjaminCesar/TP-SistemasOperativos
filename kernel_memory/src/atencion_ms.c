#include "../include/atencion_ms.h"

bool atender_memory_stick(int fd_ms) {
    uint8_t respuesta = 1;
    if (send(fd_ms, &respuesta, sizeof(uint8_t), 0) <= 0) return false;

    t_paquete* paquete = paquete_recv(fd_ms);
    if (paquete == NULL) return false;

    if (paquete->codigo_operacion != REGISTRAR_STICK) {
        log_error(logger, "Memory Stick mandó código inesperado: %d", paquete->codigo_operacion);
        paquete_destroy(paquete);
        return false;
    }

    t_registrar_stick* registro = registrar_stick_deserializar(paquete->buffer);
    paquete_destroy(paquete);

    log_info(logger, "## Memory Stick de %u bytes Conectada", registro->tamanio);
    registrar_stick(fd_ms, registro->tamanio, registro->ip, registro->puerto);
    registrar_stick_destroy(registro);

    /* La conexión queda almacenada. Las operaciones de lectura/escritura
     * detectan una eventual desconexión. */
    return true;
}
