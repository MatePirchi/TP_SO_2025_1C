#ifndef TP_2025_1C_UNDEFINED_CONFIG_H
#define TP_2025_1C_UNDEFINED_CONFIG_H

#include <stdint.h>
typedef struct {
    char* IP_MEMORIA;
    char* PUERTO_MEMORIA;
    char* PUERTO_ESCUCHA_DISPATCH;
    char* PUERTO_ESCUCHA_INTERRUPT;
    char* PUERTO_ESCUCHA_IO;
    char* ALGORITMO_CORTO_PLAZO;
    char* ALGORITMO_INGRESO_A_READY;
    uint16_t ALFA;
    uint32_t ESTIMACION_INICIAL;
    uint32_t TIEMPO_SUSPENSION;
    char* LOG_LEVEL;
} t_config_KERNEL;

extern t_config_KERNEL* KERNEL_CFG;

#endif