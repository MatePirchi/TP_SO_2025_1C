#ifndef LOGS_MEMORIA_H
#define LOGS_MEMORIA_H
#include <commons/log.h>
#include <stdlib.h>
#include <string.h>
extern t_log* logger;

void inicializar_logger(t_log_level log, bool mostrar_consola);
t_log_level string_a_log_level(char* log_level);

#endif