#include "../include/globals.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>


static void cargar_configuracion(const char* path_config);
static void validar_configuracion(void);

static void abrir_archivo_swap(void);

static void conectarse_a_kernel_memory(void);
static void informar_geometria_swap(void);

static void ciclo_de_peticiones(void);

static void atender_lectura(t_paquete* paquete);
static void atender_escritura(t_paquete* paquete);

static bool bloque_valido(uint32_t numero_bloque);

static bool leer_exactamente(off_t offset, void* destino, uint32_t tamanio);

static bool escribir_exactamente(off_t offset, const void* origen, uint32_t tamanio);

static bool enviar_respuesta(bool exitoso, uint32_t tamanio, const void* datos);

static void manejar_senial(int senial);
static void finalizar_modulo(void);


/*
 * MÓDULO: SWAP
 *
 * SERVIDOR DE:
 * - Ningún módulo.
 *
 * CLIENTE DE:
 * - Kernel Memory.
 */
int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s [Archivo Config]\n", argv[0]);

        return EXIT_FAILURE;
    }

    signal(SIGINT, manejar_senial);
    signal(SIGTERM, manejar_senial);
    signal(SIGPIPE, SIG_IGN);

    cargar_configuracion(argv[1]);
    validar_configuracion();

    logger = log_create("./swap.log", "SWAP", true, log_level_from_string(config_swap.log_level));

    if (logger == NULL) {
        fprintf(stderr, "Error: no se pudo iniciar el logger de SWAP\n");

        finalizar_modulo();
        return EXIT_FAILURE;
    }

    abrir_archivo_swap();

    conectarse_a_kernel_memory();

    log_info(logger, "## Conectado a Kernel Memory");

    informar_geometria_swap();

    ciclo_de_peticiones();

    finalizar_modulo();

    return EXIT_SUCCESS;
}


// CONFIGURACION

static void cargar_configuracion(const char* path_config) {
    config = config_create((char*) path_config);

    if (config == NULL) {
        fprintf(stderr, "Error: no se encontró el archivo de configuración: %s\n", path_config);

        exit(EXIT_FAILURE);
    }

    const char* propiedades_obligatorias[] = {
        "LOG_LEVEL",
        "SWAP_FILE_PATH",
        "SWAP_FILE_SIZE",
        "BLOCK_SIZE",
        "IP_KM",
        "PUERTO_KM"
    };

    size_t cantidad_propiedades = sizeof(propiedades_obligatorias) / sizeof(propiedades_obligatorias[0]);

    for (size_t i = 0; i < cantidad_propiedades; i++) {
        if (!config_has_property(config, (char*) propiedades_obligatorias[i])) {
            fprintf(stderr, "Error: falta la propiedad obligatoria %s\n", propiedades_obligatorias[i]);

            config_destroy(config);
            config = NULL;

            exit(EXIT_FAILURE);
        }
    }

    config_swap.log_level = config_get_string_value(config, "LOG_LEVEL");

    config_swap.swap_file_path = config_get_string_value(config, "SWAP_FILE_PATH");

    config_swap.swap_file_size = (uint32_t) config_get_int_value(config, "SWAP_FILE_SIZE");

    config_swap.block_size = (uint32_t) config_get_int_value(config, "BLOCK_SIZE");

    config_swap.ip_km = config_get_string_value(config, "IP_KM");

    config_swap.puerto_km = config_get_string_value(config, "PUERTO_KM");
}

static void validar_configuracion(void) {
    if (config_swap.swap_file_size == 0) {
        fprintf(stderr, "Error: SWAP_FILE_SIZE debe ser mayor a cero\n");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    if (config_swap.block_size == 0) {
        fprintf(stderr, "Error: BLOCK_SIZE debe ser mayor a cero\n");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    if (config_swap.swap_file_size % config_swap.block_size != 0) {
        fprintf(stderr, "Error: SWAP_FILE_SIZE debe ser múltiplo de BLOCK_SIZE\n");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    cantidad_bloques = config_swap.swap_file_size / config_swap.block_size;
}


// ARCHIVO DE SWAP

static void abrir_archivo_swap(void) {
    swap_file_fd = open(
        config_swap.swap_file_path,
        O_CREAT | O_RDWR,
        S_IRUSR |
        S_IWUSR |
        S_IRGRP |
        S_IROTH
    );

    if (swap_file_fd < 0) {
        log_error(logger, "No se pudo abrir el archivo SWAP %s: %s", config_swap.swap_file_path, strerror(errno));

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    if (ftruncate(swap_file_fd, (off_t) config_swap.swap_file_size) < 0) {
        log_error(logger, "No se pudo ajustar el archivo SWAP a %u bytes: %s", config_swap.swap_file_size, strerror(errno));

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    log_debug(logger, 
        "Archivo SWAP listo: %s - %u bytes - %u bloques de %u bytes", 
        config_swap.swap_file_path, config_swap.swap_file_size, cantidad_bloques, config_swap.block_size);
}


// CONEXION CON KM

static void conectarse_a_kernel_memory(void) {
    log_debug(logger, "Esperando que Kernel Memory inicie el servidor");

    while (modulo_activo && km_cliente < 0) {
        km_cliente = crear_conexion(config_swap.ip_km, config_swap.puerto_km, logger);

        if (km_cliente < 0) {
            usleep(250000);
        }
    }

    if (!modulo_activo) {
        finalizar_modulo();
        exit(EXIT_SUCCESS);
    }

    t_handshake* handshake = handshake_create(SWAP);

    if (handshake == NULL) {
        log_error(logger, "No se pudo crear el handshake de SWAP");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    t_buffer* buffer_handshake = handshake_serializar(handshake);

    handshake_destroy(handshake);

    if (buffer_handshake == NULL) {
        log_error(logger, "No se pudo serializar el handshake de SWAP");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    t_paquete* paquete = paquete_create(HANDSHAKE, buffer_handshake);

    if (paquete == NULL) {
        buffer_destroy(buffer_handshake);

        log_error(logger, "No se pudo crear el paquete de handshake");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    if (paquete_send(paquete, km_cliente) <= 0) {
        paquete_destroy(paquete);

        log_error(logger, "No se pudo enviar el handshake a Kernel Memory");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    paquete_destroy(paquete);

    uint8_t respuesta = 0;

    int bytes_recibidos = recv(km_cliente, &respuesta, sizeof(uint8_t), MSG_WAITALL);

    if (bytes_recibidos <= 0 || respuesta == 0) {
        log_error(logger, "Kernel Memory rechazó o interrumpió el handshake");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }
}

static void informar_geometria_swap(void) {
    t_registrar_swap* registro = registrar_swap_create(config_swap.swap_file_size, config_swap.block_size);

    if (registro == NULL) {
        log_error(logger, "No se pudo crear el registro inicial de SWAP");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    t_buffer* buffer = registrar_swap_serializar(registro);

    registrar_swap_destroy(registro);

    if (buffer == NULL) {
        log_error(logger, "No se pudo serializar la geometría de SWAP");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    t_paquete* paquete = paquete_create(REGISTRAR_SWAP, buffer);

    if (paquete == NULL) {
        buffer_destroy(buffer);

        log_error(logger, "No se pudo crear el paquete de registro de SWAP");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    if (paquete_send(paquete, km_cliente) <= 0) {
        paquete_destroy(paquete);

        log_error(logger, "No se pudo informar la geometría de SWAP a Kernel Memory");

        finalizar_modulo();
        exit(EXIT_FAILURE);
    }

    paquete_destroy(paquete);
}


// CICLO PRINCIPAL

static void ciclo_de_peticiones(void) {
    while (modulo_activo) {
        t_paquete* paquete = NULL;

        t_recv_status estado = paquete_recv_con_status(km_cliente, &paquete);

        if (estado == RECV_DESCONEXION) {
            log_warning(logger, "Kernel Memory se desconectó");

            break;
        }

        if (estado == RECV_ERROR) {
            log_error(logger, "Error al recibir una petición de Kernel Memory: %s", strerror(errno));

            break;
        }

        if (paquete == NULL) {
            log_error(logger, "Se recibió un paquete nulo desde Kernel Memory");

            break;
        }

        switch (paquete->codigo_operacion) {
            case LEER_BLOQUE_SWAP:
                atender_lectura(paquete);
                break;

            case ESCRIBIR_BLOQUE_SWAP:
                atender_escritura(paquete);
                break;

            default:
                log_warning(logger, "Código de operación no soportado: %d", paquete->codigo_operacion);

                enviar_respuesta(false, 0, NULL);
                break;
        }

        paquete_destroy(paquete);
    }
}


// LECTURA

static void atender_lectura(t_paquete* paquete) {
    t_leer_bloque_swap* pedido = leer_bloque_swap_deserializar(paquete->buffer);

    if (pedido == NULL || !bloque_valido(pedido->numero_bloque)) {
        log_error(logger, "Pedido de lectura de bloque inválido");

        enviar_respuesta(false, 0, NULL);

        leer_bloque_swap_destroy(pedido);
        return;
    }

    void* datos = malloc(config_swap.block_size);

    if (datos == NULL) {
        log_error(logger, "Sin memoria para leer el bloque %u", pedido->numero_bloque);

        enviar_respuesta(false, 0, NULL);

        leer_bloque_swap_destroy(pedido);
        return;
    }

    off_t offset = (off_t) pedido->numero_bloque * config_swap.block_size;

    bool exitoso = leer_exactamente(offset, datos, config_swap.block_size);

    if (exitoso) {
        log_info(logger, "## Lectura del bloque: %u", pedido->numero_bloque);

        enviar_respuesta(true, config_swap.block_size, datos);
    } else {
        log_error(logger, "Falló la lectura del bloque %u: %s", pedido->numero_bloque, strerror(errno));

        enviar_respuesta(false, 0, NULL);
    }

    free(datos);
    leer_bloque_swap_destroy(pedido);
}


// ESCRITURA

static void atender_escritura(t_paquete* paquete) {
    t_escribir_bloque_swap* pedido = escribir_bloque_swap_deserializar(paquete->buffer);

    if (pedido == NULL || !bloque_valido(pedido->numero_bloque) || pedido->tamanio != config_swap.block_size) {
        log_error(logger, "Pedido de escritura de bloque inválido");

        enviar_respuesta(false, 0, NULL);

        escribir_bloque_swap_destroy(pedido);
        return;
    }

    off_t offset = (off_t) pedido->numero_bloque * config_swap.block_size;

    bool exitoso = escribir_exactamente(offset, pedido->datos, pedido->tamanio);

    if (exitoso && fdatasync(swap_file_fd) < 0) {
        exitoso = false;
    }

    if (exitoso) {
        log_info(logger, "## Escritura del bloque: %u", pedido->numero_bloque);

        enviar_respuesta(true, 0, NULL);
    } else {
        log_error(logger, "Falló la escritura del bloque %u: %s", pedido->numero_bloque, strerror(errno));

        enviar_respuesta(false, 0, NULL);
    }

    escribir_bloque_swap_destroy(pedido);
}


// ACCESO AL ARCHIVO

static bool bloque_valido(uint32_t numero_bloque) {
    return numero_bloque < cantidad_bloques;
}

static bool leer_exactamente(off_t offset, void* destino, uint32_t tamanio) {
    uint32_t leidos = 0;

    while (leidos < tamanio) {
        ssize_t resultado = pread(swap_file_fd, (char*) destino + leidos, tamanio - leidos, offset + leidos);

        if (resultado < 0) {
            if (errno == EINTR) {
                continue;
            }

            return false;
        }

        if (resultado == 0) {
            return false;
        }

        leidos += (uint32_t) resultado;
    }

    return true;
}

static bool escribir_exactamente(off_t offset, const void* origen, uint32_t tamanio) {
    uint32_t escritos = 0;

    while (escritos < tamanio) {
        ssize_t resultado = pwrite(swap_file_fd, (const char*) origen + escritos, tamanio - escritos, offset + escritos);

        if (resultado < 0) {
            if (errno == EINTR) {
                continue;
            }

            return false;
        }

        if (resultado == 0) {
            return false;
        }

        escritos += (uint32_t) resultado;
    }

    return true;
}


// RESPUESTAS

static bool enviar_respuesta(bool exitoso, uint32_t tamanio, const void* datos) {
    t_respuesta_swap* respuesta = respuesta_swap_create(exitoso, tamanio, datos);

    if (respuesta == NULL) {
        return false;
    }

    t_buffer* buffer = respuesta_swap_serializar(respuesta);

    respuesta_swap_destroy(respuesta);

    if (buffer == NULL) {
        return false;
    }

    t_paquete* paquete = paquete_create(RESPUESTA_SWAP, buffer);

    if (paquete == NULL) {
        buffer_destroy(buffer);
        return false;
    }

    int resultado = paquete_send(paquete, km_cliente);

    paquete_destroy(paquete);

    return resultado > 0;
}


// FINALIZACION

static void manejar_senial(int senial) {
    (void) senial;

    modulo_activo = 0;

    if (km_cliente >= 0) {
        shutdown(km_cliente, SHUT_RDWR);
    }
}

static void finalizar_modulo(void) {
    if (km_cliente >= 0) {
        liberar_conexion(km_cliente);
        km_cliente = -1;
    }

    if (swap_file_fd >= 0) {
        close(swap_file_fd);
        swap_file_fd = -1;
    }

    if (logger != NULL) {
        log_destroy(logger);
        logger = NULL;
    }

    if (config != NULL) {
        config_destroy(config);
        config = NULL;
    }
}