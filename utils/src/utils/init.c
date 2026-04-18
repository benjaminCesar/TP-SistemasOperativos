#include "../include/init.h"

t_log* iniciar_logger(char* path, char* descripcion, char* nivel) {
	t_log_level level = log_level_from_string(nivel);
	t_log* nuevo_logger = log_create(path, descripcion, true, level);
	if(nuevo_logger == NULL){
		perror("Algo salio mal con el log, no se pudo encontrar el archivo");
        abort();
	}
	return nuevo_logger;
}

void terminar_programa(int* conexiones, t_log* logger, t_config* config) {
	// Libera conexiones, log y config 
	  
    for (int i = 0; conexiones[i] != -1; i++) {
        close(conexiones[i]);
    };
	log_destroy(logger);
	config_destroy(config);
}