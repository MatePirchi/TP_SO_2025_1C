#ifndef RTAS_A_CPU_H
#define RTAS_A_CPU_H

#include "../../utils/include/protocolo.h"
#include "../../utils/include/sockets.h"
#include "utilsPCB.h"
#include "manejo_de_io.h"
#include "semaforos.h"
#include "colas.h"
#include "planificador_medio_plazo.h"

extern t_list* listaCPUdisp;

typedef struct {
    int socketDispatch;
    int socketEscuchaInterrupt;

}t_guardar_cpu_args;

typedef struct {
    int socket_dispatch;
    int socket_interrupt;
    int idCPU;
    bool libre;
    sem_t smfEnvioInterrupt; //Semáforo que indica si CPU esta procesando una interrupcion
} t_CPUdisp;



void hacer_pedido_IO(int socketCPU, t_PCB* proceso, t_buffer* buffer);
void iniciar_proceso_por_cpu(int socketCPU);
void enviar_pedido_DUMP_a_memoria(t_PCB* pcb);
void pasar_de_exec_exit(t_PCB* proceso);
void pasar_de_bloqIO_a_exit(t_PCB* proc, t_io* ioBloq);
void mandar_proceso_bloqueado_a_exit(t_PCB* proceso);
void* guardar_nueva_cpu(void* args);
void agregar_cpu_disp(int socket_dispatch, int socket_interrupt, int idCPU);
t_PCB* buscar_y_quitar_PCB_de_ejec(int pid);
t_CPUdisp* buscar_CPU_libre();
void listar_cpus();
t_CPUdisp* encontrar_cpu_por_ID(int idCPU);
#endif