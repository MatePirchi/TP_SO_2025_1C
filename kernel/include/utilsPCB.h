#ifndef UTILS_PCB_H
#define UTILS_PCB_H
#define ESTADOS_CANTIDAD 5

#include<stdlib.h>
#include<stdio.h>
#include<netdb.h>
#include<stdbool.h>
#include<commons/temporal.h>
#include<commons/string.h>
#include <string.h>
#include "config.h"
#include "logs.h"
#include "semaforos.h"

typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCKED,
    SUSP_READY,
    SUSP_BLOCKED,
    EXIT,
    ESTADOS_TOTAL = 7// Este valor es útil para saber la cantidad de estados
} Estado;

typedef struct 
{ //Puse los tipos estos para no tener un valor definido por el compilador 
    uint32_t pid;
    uint32_t pc;
    uint32_t me[ESTADOS_TOTAL];
    uint64_t mt[ESTADOS_TOTAL];
    Estado estado;
    t_temporal* tiempo_inicio;
    char* path_pseudocodigo;
    uint32_t tamanio;
    uint64_t estimacion_rafaga;   // Para SJF
    t_temporal* tiempo_inicio_rafaga; // (para medir cuánto ejecutó realmente)
    bool desalojado_x_sjf; // Para saber si fue desalojado por SJF
} t_PCB;

t_PCB* crear_proceso(char* archivo, uint32_t tamanio);
bool iniciar_temporizador(t_PCB* pcb);
bool reiniciar_temporizador_estado(t_PCB* pcb);
bool reiniciar_temporizador_ejecucion(t_PCB* pcb);
bool guardar_mt_en_estado_actual(t_PCB* pcb);
void destruir_pcb(t_PCB* pcb);
int64_t get_estimado_restante(t_PCB* pcb);
void calcular_estimacion_rafaga(t_PCB* pcb);
void guardar_tiempo_inicio_rafaga(t_PCB* pcb);
void bloquear_proceso(t_PCB* proceso);
void desbloquear_proceso(t_PCB* proceso);

#endif