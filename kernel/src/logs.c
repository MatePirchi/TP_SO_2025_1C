#include "../include/logs.h"
t_log*main_log;


bool inicializar_logs(t_log_level level, bool mostrar_consola) {
    main_log = log_create("kernel.log", "KERNEL", mostrar_consola, level);
    log_info(main_log, "\n----------Inicio de Log kernel----------\n");
    return (main_log != NULL);
}


t_log_level string_a_log_level(char* log_level){
    if (strcmp(log_level, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(log_level, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(log_level, "INFO") == 0) return LOG_LEVEL_INFO;
    if (strcmp(log_level, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(log_level, "ERROR") == 0) return LOG_LEVEL_ERROR;
    return LOG_LEVEL_INFO; // Valor por defecto
}