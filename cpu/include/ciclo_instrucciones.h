#ifndef _CICLO_INSTRUCCIONES_H_
#define _CICLO_INSTRUCCIONES_H_
#include "../include/protocolo.h"
#include "logs.h"
#include "semaphore.h"
#include "mmu.h"
#include "cache.h"
#include "config.h"

#define CANTLETRASMOTIVO 5 //Longitud maxima del string de motivo de desalojo
extern uint32_t pid;
extern uint32_t pc;
extern sem_t smfInterrpt; //Semaforo booleano que indica si hay una interrupcion pendiente
extern char* mot_des;

typedef enum{       //Sintaxis de las instrucciones
    NOOP,           //NOOP
    WRITE,          //WRITE <direccionLogica> <contenido>
    READ,           //READ <direccionLogica> <tamanio>
    GOTO,           //GOTO <valor>
    IO,             //IO <dispositivo> <tiempo>
    INIT_PROC,      //INIT_PROC <path_archivo> <tamanio>
    DUMP_MEMORY,   //DUMP_MEMORY
    EXIT            //EXIT
}tipo_instruccion;

typedef struct{
    tipo_instruccion tipo;
    t_list* args;
}t_instr_decodeada;

void cargar_sockets(int fd_memoria, int fd_dispatch, int fd_interrupt);
void ejecutar_ciclo_de_instrucciones();
char* fetch();
void serializar_pedido_instruccion(t_buffer* buffer);
tipo_instruccion obtener_tipo_instruccion(char* instruccion);
t_instr_decodeada* decode(char* instruccion);
char* ejecutar_instruccion(t_instr_decodeada* instr);
bool check_interrupt(char* mot_des);
void desalojar_proceso(char* motivo_desalojo);
void recibir_instruccion(char** instruccion);
//*-*-*-*-*-INSTRUCCIONES*-*-*-*-*-//
void go_to(int valor);
void write_mem(int direccionLogica, char* contenido);
void read_mem(int direccionLogica, int tamanio);
void io(char* dispositivo, uint32_t tiempo);
void init_proc(char* path_archivo, uint32_t tamanio);
void dump_memory();
void exit_proc();
uint32_t calcular_direccion_fisica(int direccionLogica); //No implementado

#endif