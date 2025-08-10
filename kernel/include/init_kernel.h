#ifndef TP_2025_1C_UNDEFINED_INIT_H
#define TP_2025_1C_UNDEFINED_INIT_H

#include <commons/config.h>
#include <commons/string.h>
#include <commons/log.h>
#include <stdint.h>
#include <stdlib.h>
#include <readline/readline.h>


#include "../../utils/include/sockets.h"
#include "../../utils/include/utils.h"
#include "utilsPCB.h"
#include "colas.h"
#include "semaforos.h"
#include "config.h"
#include "logs.h"

uint8_t cargar_configuracion(t_config_KERNEL*, char*);
uint8_t generar_conexion(int*, t_config_KERNEL*);
void cerrar_programa(t_config_KERNEL*, t_list*);

#endif