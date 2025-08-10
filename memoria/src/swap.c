#include "../include/swap.h"

void* swap_memoria = NULL;
int fd_swap = -1;
size_t tamanio_swap = 0;
t_bitarray* bitmap_swap = NULL;
t_list* procesos_en_swap = NULL;


void inicializar_swap(){
    const char *path_swapfile = memoria.path_swapfile;
    tamanio_swap = (memoria.tamanio_frame * memoria.cantidad_frames) * 3;

    fd_swap = open(path_swapfile, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);
    if(fd_swap < 0) {
        log_error(logger, "Error al abrir el archivo de swap");
        return;
    }

    if (ftruncate(fd_swap, tamanio_swap) == -1) {
        log_error(logger, "Error al setear el archivo de swap");
        close(fd_swap);
        return;
    }

    swap_memoria = mmap(NULL, tamanio_swap, PROT_READ | PROT_WRITE, MAP_SHARED, fd_swap, 0);
    if (swap_memoria == MAP_FAILED) {
        log_error(logger, "Error al mapear el archivo de swap");
        close(fd_swap);
        return;
    }

    size_t bloques_swap = tamanio_swap / memoria.tamanio_frame;
    char* bitmap_data = calloc(bloques_swap, sizeof(char));
    bitmap_swap = bitarray_create_with_mode(bitmap_data, bloques_swap, MSB_FIRST);
    
    procesos_en_swap = list_create(); // Inicializar la lista de procesos en swap
    log_debug(logger, "Swap inicializado correctamente con tamaño: %zu bytes", tamanio_swap);
}
bool escribir_pagina_en_swap(int bloque, void* contenido) {
    if (bloque < 0) return false;

    size_t offset = bloque * memoria.tamanio_frame;
    if (offset + memoria.tamanio_frame > tamanio_swap) return false;

    memcpy((char*)swap_memoria + offset, contenido, memoria.tamanio_frame);
    // Asegurarse de que el contenido esté inicializado antes de llamar a msync
    // msync puede acceder a bytes no inicializados si contenido no está correctamente seteado
    msync((char*)swap_memoria + offset, memoria.tamanio_frame, MS_SYNC);
    return true;
}

bool leer_pagina_de_swap(int bloque, void* destino) {
    if (bloque < 0) return false;

    size_t offset = bloque * memoria.tamanio_frame;
    if (offset + memoria. tamanio_frame > tamanio_swap ) return false;

    memcpy(destino, swap_memoria + offset, memoria.tamanio_frame);
    return true;
}

void cerrar_swap() {
    if (swap_memoria) munmap(swap_memoria, tamanio_swap);
    if (fd_swap) close(fd_swap);
    if (bitmap_swap) {
        free(bitmap_swap->bitarray);
        bitarray_destroy(bitmap_swap);
    }
    log_debug(logger, "Swap cerrado correctamente");
}
/*
uint32_t calcular_bloque_swap(uint32_t pid, uint32_t nro_pagina) {
    return (pid * memoria.cantidad_frames + nro_pagina) % (tamanio_swap / memoria.tamanio_frame);
}*/

int asignar_bloque_swap_libre() {
    for (int i=0; i < bitarray_get_max_bit(bitmap_swap); i++) {
        if (!bitarray_test_bit(bitmap_swap, i)){
            bitarray_set_bit(bitmap_swap, i);
            return i;
        }
    }
    return -1; //No hay bloques libres
}

void liberar_bloque_swap(int bloque) {
    if (bloque >= 0 && bloque < bitarray_get_max_bit(bitmap_swap)){
        bitarray_clean_bit(bitmap_swap, bloque);
    }   
}

