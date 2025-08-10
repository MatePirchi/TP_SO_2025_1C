#include "../include/tlb.h"


int entradas_tlb;
bool algoritmoEsLRU;
entrada_tlb_t* tlb = NULL;
t_temporal* reloj_cpu = NULL;
long contador_fifo;
int indice_fifo;

void inicializar_tlb(){
    entradas_tlb = CPU_CFG->ENTRADAS_TLB;
    tlb = calloc(entradas_tlb, sizeof(entrada_tlb_t));
    reloj_cpu = temporal_create();
    algoritmoEsLRU = (strcmp(CPU_CFG->REEMPLAZO_TLB, "LRU") == 0);
    contador_fifo = 0;
    indice_fifo = 0;
}


bool buscar_en_tlb(int nro_pagina, int* nro_marco_out){
    for(int i = 0; i < entradas_tlb; i++){
        if(tlb[i].valida && tlb[i].nro_pagina == nro_pagina){
            if(algoritmoEsLRU){
                tlb[i].timestamp = temporal_gettime(reloj_cpu); // LRU update
            }
            *nro_marco_out = tlb[i].nro_marco;
            return true; // TLB Hit
        }
    }
    return false; // TLB miss
}

void agregar_a_tlb(int nro_pagina, int nro_marco){
    int i;

    for (i = 0; i < entradas_tlb; i++){
        if (!tlb[i].valida){
            tlb[i].nro_pagina = nro_pagina;
            tlb[i].nro_marco = nro_marco;
            tlb[i].valida = true;
            if(algoritmoEsLRU){
                tlb[i].timestamp = temporal_gettime(reloj_cpu);
            }
            return;
        }
    }

    //Si esta llena, aplicar algoritmo de reemplazo
    int victima;
 
    if(algoritmoEsLRU){
        victima = 0;
        long min_ts = tlb[0].timestamp;

        for (i = 1; i < entradas_tlb; i++) {
            if (tlb[i].timestamp < min_ts) {
                min_ts = tlb[i].timestamp;
                victima = i;
            }
        }    
    } else { //FIFO
        victima = indice_fifo;
        indice_fifo = (indice_fifo + 1) % entradas_tlb;
    }

    tlb[victima].nro_pagina = nro_pagina;
    tlb[victima].nro_marco = nro_marco;
    tlb[victima].valida = true;
    if(algoritmoEsLRU){
        tlb[victima].timestamp = temporal_gettime(reloj_cpu);
    }
}

void limpiar_tlb(){
    for (int i = 0; i < entradas_tlb; i++){
        tlb[i].valida = false;
    }
    indice_fifo = 0;
}

void destruir_tlb() {
    free(tlb);
    tlb = NULL;
    temporal_destroy(reloj_cpu);
    reloj_cpu = NULL;
}