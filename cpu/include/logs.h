#ifndef LOGS_CPU_H
#define LOGS_CPU_H
#include <commons/log.h>
#include <string.h>

extern t_log* cpu_log;

void inicializar_loggers(t_log_level level, int idCPU, bool mostrar_consola);
t_log_level string_a_log_level(char* log_level);
#endif