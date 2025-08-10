#ifndef PLANIFICADOR_CORTO_PLAZO_H
#define PLANIFICADOR_CORTO_PLAZO_H

#include <stdbool.h>
#include "colas.h"
#include "config.h"
#include "utilsPCB.h"
#include "logs.h"
#include "../../utils/include/protocolo.h"
#include <string.h>
#include "semaforos.h"
#include "comunicacion.h"

void iniciar_hilo_planificador_corto(pthread_t* hilo_planificador_corto);
void planificador_corto_plazo();
void sjf_sin_desalojo();
bool sjf_con_desalojo();
void planif_sin_desalojo(bool OrdenarPorSJF);
void planif_con_desalojo();
t_CPUdisp* buscar_cpu_por_id(int idCpu);

void enviar_proceso_a_cpu(t_PCB* proceso, int socket_dispatch);
t_PCB* pasar_proceso_de_ready_a_ejecucion(int indiceReady, int idCPU);


#endif