#ifndef _PLANIFICADOR_MEDIO_PLAZO_H
#define _PLANIFICADOR_MEDIO_PLAZO_H
#include "colas.h"
#include "utilsPCB.h"
#include "semaforos.h"
#include <unistd.h>
#include "../../utils/include/protocolo.h"
#include "../../utils/include/sockets.h"
typedef struct {
    t_PCB* proceso;
    pthread_t hilo_contador;
} t_proceso_bloqueado;

void agregar_proceso_a_bloqueado(t_PCB* proceso);
int quitar_proceso_de_bloqueado(t_PCB* proceso);
void contador_bloqueado(void* arg);
void pedir_swap_out(uint32_t pid);
t_proceso_bloqueado* mtx_quitar_de_cola_blocked(int pid);
#endif