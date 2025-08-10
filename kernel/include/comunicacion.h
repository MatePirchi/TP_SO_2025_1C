#ifndef COMUNICACION_KERNEL_H_
#define COMUNICACION_KERNEL_H_

#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <commons/log.h>
#include <commons/config.h>

#include "../../utils/include/sockets.h"
#include "../../utils/include/protocolo.h"
#include "../../utils/include/serializacion.h"
#include "logs.h"
#include "manejo_de_io.h"
#include "rtas_a_cpu.h"

void guardar_socket_escucha_interrupt(int interrupt_server_fd);
int server_escuchar(char* server_name, int server_socket);
void procesar_conexion_dispatch(void* void_args);
void escuchar_dispatch(void* args);
void manejar_interrupcion_y_quitar_de_ejec(t_CPUdisp* cpu, t_PCB* proceso, char* motivoDesalojo);
void enviar_interrupcion_a_cpu(int socket_cpu, int pid, char* motivoDesalojo);
void esperar_pedido_dispatch(t_CPUdisp* cpu, t_PCB* proceso) ;
void recibir_rta_intrrpt(int socket_cpu, t_PCB* proceso, op_code cop);
bool pid_recibido_es_valido(t_PCB* proceso, int cliente_socket);

#endif