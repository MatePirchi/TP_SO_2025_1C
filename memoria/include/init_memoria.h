#ifndef TP_2025_1C_UNDEFINED_INIT_H_KERNEL
#define TP_2025_1C_UNDEFINED_INIT_H_KERNEL //dsp les digo porq puse esto

#include <stdint.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <math.h>
#include "../../utils/include/utils.h"
#include "config.h"
#include "logs.h"


extern uint32_t CANTIDAD_NIVELES;
extern uint32_t ENTRADAS_POR_TABLA;
extern void* memoria_principal;


typedef struct {
    uint32_t pid; // ID del proceso
    uint32_t cantidad_accesos_a_tablas; // Contador de accesos a tablas de páginas
    uint32_t cantidad_instrucciones; // Contador de instrucciones ejecutadas
    uint32_t cantidad_bajadas_swap; // Contador de bajadas desde swap
    uint32_t cantidad_subidas_swap; // Contador de subidas desde swap
    uint32_t cantidad_subidas_memoria; // Contador de subidas a memoria
    uint32_t cantidad_lecturas; // Contador de lecturas
    uint32_t cantidad_escrituras; // Contador de escrituras
} t_metricas_proceso;

typedef struct {
    uint32_t nro_frame; // Número de frame
    bool presente; // Indica si la página está presente en memoria
    bool modificado; // Indica si la página ha sido modificada  
    bool uso; // Indica si la página ha sido usada
    void* siguiente_tabla; // Puntero a la siguiente tabla de páginas
} t_entrada_tabla_de_pagina;

typedef struct {
    t_list* entradas; // Lista de entradas de tabla de páginas
} t_tabla_de_paginas;

typedef struct {
    uint32_t pid; // ID del proceso
    uint32_t tamanio;
    t_list* instrucciones;
    t_tabla_de_paginas* tabla_raiz; // Tabla de páginas del proceso
    t_metricas_proceso* metricas; // Métricas del proceso
} t_tabla_proceso;

typedef struct {
    t_list* numBloques;
    t_tabla_proceso* proceso;
} t_proceso_en_swap;

/*
// Al menos tenemos uno solo de este struct blasfemico
typedef struct {
    uint32_t PUERTO_ESCUCHA;
    uint32_t TAM_MEMORIA;
    uint32_t TAM_PAGINA;
    uint32_t ENTRADAS_POR_TABLA;
    uint32_t CANTIDAD_NIVELES;
    uint32_t RETARDO_MEMORIA;
    char* PATH_SWAPFILE;
    uint32_t RETARDO_SWAP;
    char* LOG_LEVEL;
    char* DUMP_PATH;
} t_config_memoria;

static t_config_memoria* initialize_cfg() {
    t_config_memoria* cfg = malloc(sizeof(t_config_memoria));
    cfg->PATH_SWAPFILE = NULL;
    cfg->LOG_LEVEL = NULL;
    cfg->DUMP_PATH = NULL;
    return cfg;
}
typedef struct {
    uint32_t nro_frame;
    bool presente;
    bool modificado;
    bool uso;
    void* siguiente_tabla; 
} t_entrada_tabla_de_pagina;

typedef struct {
    t_list* entradas; // Lista de entradas de tabla de páginas
} t_tabla_de_paginas;

typedef struct {
    uint32_t pid;
    t_tabla_de_paginas* tabla_raiz; // tabla de páginas del proceso
    t_metricas_proceso* metricas; // métricas del proceso
} t_tabla_proceso;
*/
#include "../../utils/include/sockets.h"

#define MODULENAME "MEMORIA"

void cerrar_programa();
int server_escuchar(char*, int);
t_log_level nivel_log(char* log_level);

void liberar_tabla_recursiva(t_tabla_de_paginas* tabla);
void inicializar_memoria(char* ruta_configuracion, bool mostrar_consola);
t_tabla_de_paginas* crear_tabla_recursiva(int nivel_actual, int nivel_final, uint32_t cantidad_paginas);
t_tabla_proceso* crear_tabla_de_paginas(uint32_t pid, uint32_t cantidad_paginas);
int buscar_frame_libre();


#endif
