#ifndef COMUNICACION_MEMORIA_H_
#define COMUNICACION_MEMORIA_H_

#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <inttypes.h>
#include <commons/log.h>
#include <commons/config.h>

#include "config.h"
#include "logs.h"

#include "../../utils/include/sockets.h"
#include "../../utils/include/protocolo.h"
#include "../../utils/include/serializacion.h"
#include "recibir_proc.h"
#include "respuestas_a_cpu.h"

int server_escuchar(char* server_name, int server_socket);


#endif