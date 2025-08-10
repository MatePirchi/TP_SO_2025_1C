#include "../include/semaforos.h"
sem_t smfPlanifLargo; //Semaforo contador indica cuantos procesos quieren pasar a ready (los que estan en NEW + los de SUSP_READY)
sem_t smfMemFull; //Semaforo binario que indica si planif largo esta esperando a que haya memoria disponible. 1 Si no esta esperando, 0 si si lo esta;
sem_t smfPlanifCorto; //Semaforo contador indica cuantos procesos quieren pasar a Ejec (los que estan en Ready)
sem_t smfCPUsLibres;
sem_t smfExit;
pthread_mutex_t mtxEscuchaIntrrpt;
pthread_mutex_t mtxAccesoReady;
pthread_mutex_t mtxAccesoEjec;
pthread_mutex_t mtxAccesoCPUdisp;
pthread_mutex_t mtxAccesoNew;
pthread_mutex_t mtxAccesoBlock; //Mutex para acceder a la cola de bloqueados
pthread_mutex_t mtxAccesoSuspBlock;
pthread_mutex_t mtxAccesoSuspReady;
pthread_mutex_t mtxAccesoListaIO;
pthread_mutex_t mtxAccesoPID;

void inicializar_semaforos() {
    sem_init(&smfPlanifLargo, 0, 0);
    sem_init(&smfMemFull, 0, 1);
    sem_init(&smfPlanifCorto, 0, 0);
    sem_init(&smfCPUsLibres, 0, 0);
    sem_init(&smfExit, 0, 0);
    pthread_mutex_init(&mtxEscuchaIntrrpt, NULL);
    pthread_mutex_init(&mtxAccesoReady, NULL);
    pthread_mutex_init(&mtxAccesoEjec, NULL);
    pthread_mutex_init(&mtxAccesoCPUdisp, NULL);
    pthread_mutex_init(&mtxAccesoNew, NULL);
    pthread_mutex_init(&mtxAccesoBlock, NULL);
    pthread_mutex_init(&mtxAccesoSuspBlock, NULL);
    pthread_mutex_init(&mtxAccesoSuspReady, NULL);
    pthread_mutex_init(&mtxAccesoListaIO, NULL);
    pthread_mutex_init(&mtxAccesoPID, NULL); // Mutex para acceder a la lista de PIDs
    log_debug(main_log, "Semáforos inicializados");
    log_trace(main_log, "   smfPlanifLargo, smfMemFull, smfPlanifCorto, smfCPUsLibres, mtxEscuchaIntrrpt, smfExit, mtxAccesoReady, mtxAccesoEjec, mtxAccesoCPUdisp, mtxAccesoNew, mtxAccesoBlock, mtxAccesoSuspBlock, mtxAccesoSuspReady, mtxAccesoListaIO");

}

void destruir_semaforos() {
    sem_destroy(&smfPlanifLargo);
    sem_destroy(&smfMemFull);
    sem_destroy(&smfPlanifCorto);
    sem_destroy(&smfCPUsLibres);
    sem_destroy(&smfExit);
    pthread_mutex_destroy(&mtxEscuchaIntrrpt);
    pthread_mutex_destroy(&mtxAccesoReady);
    pthread_mutex_destroy(&mtxAccesoEjec);
    pthread_mutex_destroy(&mtxAccesoCPUdisp);
    pthread_mutex_destroy(&mtxAccesoNew);
    pthread_mutex_destroy(&mtxAccesoBlock);
    pthread_mutex_destroy(&mtxAccesoSuspBlock);
    pthread_mutex_destroy(&mtxAccesoSuspReady);
    pthread_mutex_destroy(&mtxAccesoListaIO);
    log_debug(main_log, "Semáforos destruidos");
}

//Postea semaforo binario, es decir, mantiene su valor maximo en 1
//Solo hace post si el semaforo esta en 0
void post_smf_binario(sem_t* sem) {
    int valorSem;
    sem_getvalue(sem, &valorSem);
    if(valorSem == 0) {
        sem_post(sem);
    }
}

