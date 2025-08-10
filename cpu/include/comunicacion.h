#ifndef COMUNICACION_CPU_H_
#define COMUNICACION_CPU_H_
#include "ciclo_instrucciones.h"
#include "logs.h"
#include "../../utils/include/protocolo.h"
void escuchar_interrupt(int socket_interrupt);
void recibir_pc_y_pid(int socket_dispatch);
void atender_kernel_dispatch(int socket_kernel);

#endif