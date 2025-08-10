#include "../include/logs.h"


t_log* logger;

void inicializar_logger(t_log_level level, bool mostrar_consola){
    logger = log_create("memoria.log", "Memoria", mostrar_consola, level);
    if (logger == NULL) {
        fprintf(stderr, "No se pudo crear el logger de memoria\n");
        exit(EXIT_FAILURE);
    }
    log_debug(logger, "\n----------Inicio de Log Memoria----------\n");
}

t_log_level string_a_log_level(char* log_level){
    if (log_level == NULL) return LOG_LEVEL_INFO; // Valor por defecto si es NULL
    if (strcmp(log_level, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(log_level, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(log_level, "INFO") == 0) return LOG_LEVEL_INFO;
    if (strcmp(log_level, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(log_level, "ERROR") == 0) return LOG_LEVEL_ERROR;
    return LOG_LEVEL_INFO; // Valor por defecto
}
