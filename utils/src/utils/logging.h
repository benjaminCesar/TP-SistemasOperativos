#ifndef LOGGING_H_
#define LOGGING_H_

#include <stdlib.h>
#include <commons/log.h>

t_log* create_logger(char* loggingPath, char *processName, bool isActiveConsole, t_log_level level);

#endif