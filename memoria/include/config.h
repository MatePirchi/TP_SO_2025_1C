#ifndef CONFIG_MEMORIA_H
#define CONFIG_MEMORIA_H

#include <commons/config.h>
#include <commons/bitarray.h>

typedef struct {
    //configuración
    uint32_t puerto_escucha; // Puerto de escucha del servidor de memoria
    uint32_t tamanio_memoria; // Tamaño total de la memoria
    uint32_t tamanio_frame; // Tamaño de cada frame
    uint32_t entradas_por_tabla; // Cantidad de entradas por tabla de páginas
    uint32_t cantidad_niveles; // Cantidad de niveles de la tabla de páginas
    uint32_t retardo_memoria; // Retardo de acceso a memoria
    uint32_t retardo_swap; // Retardo de acceso a swap
    
    char* log_level; // Nivel de log 
    char* path_swapfile; // Ruta del archivo de swap
    char* dump_path; // Ruta del archivo de dump

    //Datos de ejecución
    uint32_t cantidad_frames; // Cantidad total de frames en memoria
    void* memoria_principal; // Memoria principal
    t_bitarray* bitmap_frames; // Bitmap para gestionar frames libres
    t_list* tablas_por_proceso; // Lista de tablas de páginas por proceso
} t_memoria;

extern t_memoria memoria;

#endif