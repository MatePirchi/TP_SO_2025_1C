#ifndef MMU_H
#define MMU_H

#include "config.h"
#include <math.h>
#include "../../utils/include/protocolo.h"
#include "tlb.h"
#include "logs.h"
extern int tamanio_pagina_mem;
void cargar_datos_memoria(int tamanio);
int get_desplazamiento(uint32_t direccion_logica);
int get_nro_pagina(uint32_t direccion_logica);
uint32_t get_direccion_fisica(uint32_t direccion_logica, int pid, int fd_memoria);
uint32_t pedir_nro_marco(uint32_t direccion_logica, int pid, int fd_memoria);
#endif
