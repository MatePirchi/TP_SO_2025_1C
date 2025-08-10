#ifndef PLANIFICADOR_LARGO_PLAZO_H
#define PLANIFICADOR_LARGO_PLAZO_H

#include <stdbool.h>
#include "colas.h"
#include "config.h"
#include "utilsPCB.h"
#include "logs.h"
#include "../../utils/include/protocolo.h"
#include "../../utils/include/sockets.h"
#include <string.h>
#include "semaforos.h"
#include "comunicacion.h"
typedef struct {
    uint32_t pid;
    uint32_t tamanio;
    char* path_pseudocodigo;
}t_nuevo_proceso;

void iniciar_hilo_planificador_largo(pthread_t* hilo_planificador_largo, pthread_t* hilo_finalizador_procs);
void inicializar_planificacion(char* pathPseudPrim, int tamanioPrim);
void manejar_fifo();
void intentar_pasar_primer_proc_de_new_a_ready();
void intentar_pasar_primer_proc_de_suspReady_a_ready();
void reordenar_cola_new(bool ordenarPorSJF);
void reordenar_cola_susp_ready(bool ordenarPorSJF);
void manejar_proceso_mas_chico();
bool pedido_memoria(t_PCB* nuevo_proceso);
bool pedir_swap_in(uint32_t pid);
bool enviar_nuevo_proc (t_nuevo_proceso* nuevo_proceso, int socket_cliente);
void serializar_proceso_nuevo(t_buffer* buffer, t_nuevo_proceso* nuevo_proceso);
void* planificador_a_largo_plazo(void* args);
void agregar_proceso_a_new(t_PCB* proceso);
void finalizar_proceso(t_PCB* proceso);
void finalizador_de_procs();

#endif