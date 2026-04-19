#include <main.h>


int main(int argc, char* argv[]) {

    saludar("kernel_scheduler");
    printf("argc %i\n",argc);

    if (argc < TOT_ARGS){
        printf("faltan argumentos! %i\n",TOT_ARGS);
        return EXIT_FAILURE;
    }
    
    t_config* config = config_create(argv[1]);
    char* level = config_get_string_value (config, "LOG_LEVEL");
    t_log* logger = log_create("scheduler.log", "sched", true, log_level_from_string(level));	

    log_debug(logger, "LOG_LEVEL %s",level);
    log_info(logger, "kernel_scheduler OK");

    return EXIT_SUCCESS;
}
