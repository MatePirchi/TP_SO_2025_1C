#ifndef TLB_H
#define TLB_H
#include <stdlib.h>
#include <stdbool.h>
#include<commons/temporal.h>
#include "config.h"
#include "logs.h"


typedef struct {
    int nro_pagina;
    int nro_marco;
    uint64_t timestamp; //PAra LRU
    bool valida;        //Para saber si esta ocuapada
} entrada_tlb_t;

void inicializar_tlb();
bool buscar_en_tlb(int nro_pagina, int* nro_marco_out);
void agregar_a_tlb(int nro_pagina, int nro_marco);
void limpiar_tlb();
void destruir_tlb();


#endif
