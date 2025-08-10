#ifndef TP_2025_1C_UNDEFINED_CONFIG_H
#define TP_2025_1C_UNDEFINED_CONFIG_H

#include <stdint.h>
typedef struct {
    char* IP_MEMORIA;
    uint16_t PUERTO_MEMORIA;
    char* IP_KERNEL;
    uint16_t PUERTO_KERNEL_DISPATCH;
    uint16_t PUERTO_KERNEL_INTERRUPT;
    uint16_t ENTRADAS_TLB;
    char* REEMPLAZO_TLB;
    uint16_t ENTRADAS_CACHE;
    char* REEMPLAZO_CACHE;
    uint16_t RETARDO_CACHE;
    char* LOG_LEVEL;
} t_config_cpu;

extern t_config_cpu* CPU_CFG;

#endif