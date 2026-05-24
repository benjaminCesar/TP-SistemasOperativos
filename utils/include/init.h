#ifndef INIT_H_
#define INIT_H_

#include "init.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>
#include <commons/config.h>

t_log* iniciar_logger(char* path, char* descripcion, char* nivel);
void terminar_programa(int* conexiones, t_log* logger, t_config* config);

#endif 