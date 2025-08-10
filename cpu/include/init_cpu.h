#ifndef TP_2025_1C_UNDEFINED_INIT_H
#define TP_2025_1C_UNDEFINED_INIT_H

#include <commons/config.h>
#include <commons/string.h>
#include <commons/log.h>
#include <stdint.h>
#include <stdlib.h>
#include <readline/readline.h>

#include "../../utils/include/sockets.h"
#include "../../utils/include/protocolo.h"
#include "../../utils/include/utils.h"
#include "config.h"
#include "logs.h"
#include "mmu.h"

uint8_t cargar_configuracion(t_config_cpu*, char*);
uint8_t generar_conexiones(int*, int*, int*,t_config_cpu*, int);
void cerrar_programa(t_log*, t_config_cpu*);
void conectar_a_kernel_interrupt(int* kernel_i_fd, t_config_cpu *config);
void conectar_a_memoria(int* memoria_fd, t_config_cpu *config);
uint8_t conectar_a_kernel_dispatch(int* kernel_d_fd, t_config_cpu *config);
void conectar_a_kernel(int* kernel_d_fd, int* kernel_i_fd, t_config_cpu *config, int idCPU);


#endif