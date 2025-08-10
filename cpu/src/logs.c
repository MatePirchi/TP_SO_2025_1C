#include "../include/logs.h"
t_log* cpu_log;

void inicializar_loggers(t_log_level level, int idCPU, bool mostrar_consola) {
    char nombre_log[256], nombre_proceso[256];
    snprintf(nombre_log, sizeof(nombre_log), "cpu_%d.log", idCPU);
    snprintf(nombre_proceso, sizeof(nombre_proceso), "CPU%d", idCPU);

    cpu_log = log_create(nombre_log, nombre_proceso, mostrar_consola, level);

    log_debug(cpu_log, "\n----------Inicio de Log CPU %d----------\n", idCPU);
}

t_log_level string_a_log_level(char* log_level){
    if (strcmp(log_level, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(log_level, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(log_level, "INFO") == 0) return LOG_LEVEL_INFO;
    if (strcmp(log_level, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(log_level, "ERROR") == 0) return LOG_LEVEL_ERROR;
    return LOG_LEVEL_INFO; // Valor por defecto
}