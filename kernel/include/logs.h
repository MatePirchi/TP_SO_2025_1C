#ifndef TP_2025_1C_UNDEFINED_LOGS_H
#define TP_2025_1C_UNDEFINED_LOGS_H

#include <commons/log.h>
#include <string.h>

// Logs generales del programa
extern t_log* main_log;

bool inicializar_logs(t_log_level level, bool mostrar_consola);
t_log_level string_a_log_level(char* log_level);


#endif