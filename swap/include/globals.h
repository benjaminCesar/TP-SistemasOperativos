#ifndef SWAP_GLOBALS_H_
#define SWAP_GLOBALS_H_

#include <stdbool.h>
#include <signal.h>
#include <stdint.h>
#include <sys/socket.h>

#include <commons/config.h>
#include <commons/log.h>

#include <conexiones/cliente.h>
#include <tads/handshake.h>
#include <tads/operaciones_km_swap.h>
#include <tads/paquete.h>

typedef struct {
    char* log_level;
    char* swap_file_path;

    uint32_t swap_file_size;
    uint32_t block_size;

    char* ip_km;
    char* puerto_km;
} t_swap_config;

extern t_swap_config config_swap;

extern t_log* logger;
extern t_config* config;

extern int km_cliente;
extern int swap_file_fd;

extern uint32_t cantidad_bloques;

extern volatile sig_atomic_t modulo_activo;

#endif