#ifndef MANEJO_MEMORIA_H
#define MANEJO_MEMORIA_H

#include <math.h>
#include <time.h>
#include "../../utils/include/protocolo.h"
#include "config.h"
#include "logs.h"
#include "swap.h"


/*typedef struct{
    uint32_t pid;
    uint32_t tamanio;
    t_list* lista_instrucciones; // Lista de instrucciones del proceso
}t_proc_memoria;*/

//extern t_proc_memoria* vectorProcs[NUM_MAX_PROCESOS]; // Vector provisorio para guardar los procesos
/* Esta contenido en el t_memoria de config.h
typedef struct {
    void* memoria_principal;
    uint32_t tamanio_memoria;
    uint32_t tamanio_frame;
    uint32_t cantidad_frames;
    t_bitarray* bitmap_frames;
    t_list* tablas_por_proceso; 
} t_memoria;*/



int hay_frames_libres(int cantidad);
void finalizar_proceso(uint32_t pid);
void destruir_instrucciones(t_list* instrucciones);
void liberar_frames_tabla(t_tabla_de_paginas* tabla);
void destruir_tabla(t_tabla_de_paginas* tabla);
void eliminar_proceso_de_lista(uint32_t pid);
void imprimir_metricas_proceso(t_metricas_proceso* metricas);

void leer_memoria_fisica(uint32_t frame, uint32_t offset, void* destino, size_t tamanio);
void escribir_memoria_fisica(uint32_t frame, uint32_t offset, void* origen, size_t tamanio);
uint32_t get_offset(uint32_t direccionFisica);
uint32_t get_nro_frame(uint32_t direccionFisica);
bool escribir_con_dir_fisica(uint32_t pid, uint32_t direccionFisica, char* contenido);
bool leer_con_dir_fisica(uint32_t pid, uint32_t direccionFisica, uint32_t tamanio, void* contenido);
bool actualizar_pagina(uint32_t pid, uint32_t direccionFisica, void* contenido, size_t tamanio);
void hacer_memory_dump(uint32_t pid);
void dump_recursivo(t_tabla_de_paginas* tabla, int nivel_actual, int cantidad_niveles, FILE* archivo_dump);
bool swap_out(t_tabla_proceso* proceso);
bool swap_in(t_proceso_en_swap* proceso_swap);
t_proceso_en_swap* buscar_proceso_en_swap(uint32_t pid);





t_tabla_proceso* buscar_tabla_proceso(uint32_t pid);
t_entrada_tabla_de_pagina* buscar_entrada_tabla(t_tabla_proceso* proceso, uint32_t nro_de_pagina);
uint32_t devolver_marco(uint32_t pid, uint32_t nro_pagina);


#endif
