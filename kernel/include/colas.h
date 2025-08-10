#ifndef COLAS_H
#define COLAS_H

#include <commons/collections/list.h>
#include "utilsPCB.h"
#include "logs.h"
#include "semaforos.h"
#define PRIMERA_POS 0 //Para que el codigo sea mas legible

extern t_list* cola_ejec;
extern t_list* cola_new;
extern t_list* cola_ready;
extern t_list* cola_susp_ready;
extern t_list* listaCPUdisp;
extern t_list* cola_exit;
extern t_list* cola_blocked;
extern t_list* cola_susp_blocked;
extern bool esperando_CPU_o_proc;

typedef struct{
    char* nombreIO;
    t_list* cola_bloq_nomIO;
}t_colas_bloq_io;
typedef struct {
    t_PCB* proceso;
    int idCpu;
} t_proceso_ejecucion;




void inicializar_colas();
void destruir_colas();
void remover_proceso_de_cola(t_list* cola, int indice);
void agregar_proceso_a_cola(t_list* cola, t_PCB* proceso, Estado estado);
t_proceso_ejecucion* quitar_proc_ejecucion(int pid);
void agregar_proceso_a_ejecucion(t_PCB* proceso, int idCPU);
void* mtx_list_get(t_list* cola, int index, pthread_mutex_t* mtxAcceso);
int mtx_list_size(t_list* cola, pthread_mutex_t* mtxAcceso);
bool mtx_list_is_empty(t_list* cola, pthread_mutex_t* mtxAcceso);
void mtx_remover_proceso_de_cola(t_list* cola, int indice, pthread_mutex_t* mtxAcceso);
void mtx_agregar_proceso_a_cola(t_list* cola, t_PCB* proceso, pthread_mutex_t* mtxAcceso, Estado estado);
bool mtx_remover_proceso_de_cola_sin_indice(t_list* cola, t_PCB* proceso, pthread_mutex_t* mtxAcceso);



#endif // COLAS_H
