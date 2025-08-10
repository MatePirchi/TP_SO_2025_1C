#ifndef SWAP_H
#define SWAP_H

#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <commons/bitarray.h>
#include "init_memoria.h"

extern t_list* procesos_en_swap;

void inicializar_swap();
bool escribir_pagina_en_swap(int bloque, void* contenido);
bool leer_pagina_de_swap(int bloque, void* destino);
void cerrar_swap();
int asignar_bloque_swap_libre();
void liberar_bloque_swap(int bloque);

#endif 