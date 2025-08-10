#ifndef MAIN_KERNEL_H_
#define MAIN_KERNEL_H_

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/error.h>

#include "comunicacion.h"

#include "../../utils/include/sockets.h"
#include "../../utils/include/protocolo.h"
#include "init_kernel.h"
#include "planificador_a_largo_plazo.h"
#include "planificador_corto_plazo.h"
#include "utilsPCB.h"
#include "logs.h"
#include "config.h"
#include "comunicacion.h"

extern t_log* main_log;

#define MODULENAME "KERNEL"
#define SERVERNAME "KERNEL_SERVER"



static t_config_KERNEL* initialize_cfg();


#endif