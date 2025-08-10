#ifndef CACHE_CPU_H
#define CACHE_CPU_H

#include "../../utils/include/protocolo.h"
#include <commons/collections/list.h>
#include "logs.h"
#include "config.h"
#include "mmu.h"

typedef struct {
    int pagina;
    uint32_t dirLogica;
    void* contenido;
    bool m;
    bool u;
} t_entrada_cache;

void inicializar_cache();
void guardar_y_limpiar_cache_en_memoria(int socket_memoria, int pid);
void limpiar_entrada_cache(t_entrada_cache* entrada);
t_entrada_cache* buscar_entrada_cache(int pagina);
t_entrada_cache* buscar_entrada_cache_vacia();
void escribir_cache(uint32_t dirLogica, void* contenido, size_t tamanio, int socket_memoria, int pid);
char* leer_cache(uint32_t dirLogica, size_t tamanio, int socket_memoria, int pid);
t_entrada_cache* traer_pag_a_cache(uint32_t dirLogica, int pagina, int socket_memoria, int pid);
void sobreescribir_entrada_cache(t_entrada_cache* victima, int pagina, void* contenido, bool m, bool u);
t_entrada_cache* reemplazo_cache(bool esCLOCK); 
t_entrada_cache* reemplazo_clock();
t_entrada_cache* reemplazo_clock_m();
void* pedir_pagina_a_mem(uint32_t dirFisica, int socket_memoria, int pid);
void actualizar_memoria(t_entrada_cache* entrada, int socket_memoria, int pid);

#endif