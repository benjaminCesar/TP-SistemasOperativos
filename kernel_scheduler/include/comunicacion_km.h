#ifndef KS_COMUNICACION_KM_H_
#define KS_COMUNICACION_KM_H_

#include "globals.h"

bool iniciar_receptor_kernel_memory(void);
void detener_receptor_kernel_memory(void);

bool memoria_iniciar_proceso(uint32_t pid, const char* path);
bool memoria_finalizar_proceso(uint32_t pid);
t_codigo_operacion memoria_crear_segmento(uint32_t pid, uint32_t id_segmento, uint32_t tamanio);
bool memoria_eliminar_segmento(uint32_t pid, uint32_t id_segmento);
bool memoria_suspender_proceso(uint32_t pid);
bool memoria_dessuspender_proceso(uint32_t pid);
uint32_t memoria_espacio_libre(bool* ok_out);

/* Para STDOUT/STDIN. Las direcciones son lógicas, tal como exige el
 * contrato Kernel Scheduler -> Kernel Memory. memoria_leer reserva el
 * buffer de salida y el caller debe liberarlo. */
t_codigo_operacion memoria_leer(uint32_t pid, uint32_t direccion_logica,
                                uint32_t tamanio, void** datos_out);
t_codigo_operacion memoria_escribir(uint32_t pid, uint32_t direccion_logica,
                                    uint32_t tamanio, const void* datos);

/* Envía una única operación. Las respuestas son recibidas por un hilo
 * dedicado, lo que permite procesar MEMORIA_AMPLIADA, MEMORIA_CORRUPTA y
 * COMPACTAR aun cuando no haya una syscall esperando. El caller debe
 * destruir el paquete devuelto. */
t_paquete* memoria_enviar_y_esperar(t_codigo_operacion codigo, t_buffer* buffer);

#endif
