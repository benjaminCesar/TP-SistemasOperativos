#include <utils/hello.h>
#include "../include/globals.h"

void cargar_configuracion(char* path_config);
void finalizar_modulo();

/*
MODULO: KERNEL_SCHEDULER
	SERVIDOR DE: CPUs, IOs
	CLIENTE DE: KERNEL_MEMORY
*/
int main(int argc, char* argv[]) {
    cargar_configuracion(argv[1]);
    logger = log_create("./kernel_scheduler.log", "KERNEL_SCHEDULER", 1, log_level_from_string(config_ks.log_level));
    if (logger == NULL) {
        fprintf(stderr, "Error: no se inicio el log correctamente");
        string_array_destroy(config_ks.queues_aglorithms);
        config_destroy(config);
        abort();
    }

    char* path_inicial = argv[2];

    finalizar_modulo();
    return 0;
}

void cargar_configuracion(char* path_config) {
    config = config_create(path_config);
    if (config == NULL) {
        fprintf(stderr, "Error: no se encontro el archivo de configuracion en: %s\n", path_config);
        abort();
    }

    config_ks.log_level               = config_get_string_value(config, "LOG_LEVEL");
    config_ks.planification_algorithm = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    config_ks.queue_preemption        = config_get_string_value(config, "QUEUE_PREEMPTION");
    config_ks.rr_quantum              = config_get_int_value(config, "RR_QUANTUM");
    config_ks.suspension_timeout      = config_get_int_value(config, "SUSPENSION_TIMEOUT");

    config_ks.puerto_escucha          = config_get_string_value(config, "PUERTO_ESCUCHA");
    config_ks.ip_km                   = config_get_string_value(config, "IP_KM");
    config_ks.puerto_km               = config_get_string_value(config, "PUERTO_KM");

    // Devuelve char** terminado en NULL. Hay que liberarlo con string_array_destroy()
    // porque config_get_array_value() crea una copia nueva
    config_ks.queues_algorithms = config_get_array_value(config, "QUEUES_ALGORITHMS");
}

void finalizar_modulo() {
    string_array_destroy(config_ks.queues_aglorithms);
    config_destroy(config);

    log_destroy(logger);
}
