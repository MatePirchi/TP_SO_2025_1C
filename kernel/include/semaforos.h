#ifndef SEMAFOROS_H
#define SEMAFOROS_H
#include <semaphore.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include <stdlib.h>
#include "logs.h"

extern sem_t smfPlanifLargo; //Semaforo contador indica cuantos procesos quieren pasar a ready (los que estan en NEW + los de SUSP_READY)
extern sem_t smfMemFull; //Semaforo binario que indica si planif largo esta esperando a que haya memoria disponible. 1 Si no esta esperando, 0 si si lo esta;
extern sem_t smfPlanifCorto; //Semaforo contador indica cuantos procesos quieren pasar a Ejec (los que estan en Ready)
extern sem_t smfCPUsLibres;
extern sem_t smfExit;
extern pthread_mutex_t mtxEscuchaIntrrpt;
extern pthread_mutex_t mtxAccesoReady;
extern pthread_mutex_t mtxAccesoEjec;
extern pthread_mutex_t mtxAccesoCPUdisp;
extern pthread_mutex_t mtxAccesoNew;
extern pthread_mutex_t mtxAccesoBlock;
extern pthread_mutex_t smfBlocked;
extern pthread_mutex_t mtxAccesoSuspBlock;
extern pthread_mutex_t mtxAccesoSuspReady;
extern pthread_mutex_t mtxAccesoListaIO;
extern pthread_mutex_t mtxAccesoPID;

void inicializar_semaforos(); 
void destruir_semaforos();
void post_smf_binario(sem_t* sem);
void destruir_semaforos();



#endif// SEMAFOROS_H