#ifndef KERNEL_MANEJO_IO_H_
#define KERNEL_MANEJO_IO_H_
//#include "../include/main.h"
#include "logs.h"
#include "../../utils/include/serializacion.h"
#include "../../utils/include/protocolo.h"
#include "../../utils/include/sockets.h"
#include <commons/collections/list.h>
#include "semaforos.h"


typedef struct {//Lista de todos los tipos de IO creados 
    char* nombreIO;
    t_list* listaInstanciasIO; //LIsta de instancias de IO con nombre = "nombreIO"
    t_list* procsBloqueados;
    sem_t smfCantIOLibres; //Semaforo contador para todas las instancias libres de este tipo
} t_io; 

typedef struct {//lista de distintas instancias de IO bajo el mismo nombre
    bool estaLibre;
    int socketIO;
} t_instanciaIO;

extern t_list * listaIOs;
void esperar_conexion_IO(void* args);
void* recibir_IO_y_guardar_referencia(void* arg1);
t_io* buscar_tipo_IO(char* nombreIO);
void agregar_IO_a_lista(char* nombreIO, int socketIO);
void quitar_instancia_IO(t_io* ioBuscado, t_instanciaIO* instanciaBuscada);
t_instanciaIO *buscar_instancia_libre(t_io* ioBuscado);
bool enviar_solicitud_IO_a_socket(int socketIO, uint32_t tiempoSleep, int pid);
bool enviar_solicitud_a_IO_disponible(t_io* ioBuscado, uint32_t tiempoSleep, int pid);
void listar_nombres_e_instacias_IO();
void io_agregar_proceso_a_bloqueado(void* proceso, t_io* ioBuscado);
void io_quitar_proceso_de_bloqueado(void* proceso, t_io* ioBuscado);


#endif