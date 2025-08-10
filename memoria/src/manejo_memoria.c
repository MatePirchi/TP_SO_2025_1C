#include "../include/manejo_memoria.h"

extern t_log* logger;

int hay_frames_libres(int cantidad) {
    int frames_libres = 0;
    for (int i = 0; i < memoria.cantidad_frames; i++) {
        if (!bitarray_test_bit(memoria.bitmap_frames, i)) {
            frames_libres++;
            if (frames_libres >= cantidad) {
                return 1; // Hay suficientes frames libres
            }
        }
    }
    return 0; // No hay suficientes frames libres
}



void finalizar_proceso(uint32_t pid) {
    t_tabla_proceso* proceso = buscar_tabla_proceso(pid);
    if (!proceso) {
        log_error(logger, "Proceso no encontrado para PID %d", pid);
        return;
    }
    log_debug(logger, "Finalizando proceso con PID %d", pid);

    liberar_frames_tabla(proceso->tabla_raiz); //Ambos hacen free de la tabla_raiz?
    destruir_tabla(proceso->tabla_raiz);
    imprimir_metricas_proceso(proceso->metricas);
    
    eliminar_proceso_de_lista(pid);

    destruir_instrucciones(proceso->instrucciones);
    free(proceso->metricas);
    free(proceso);
}

void destruir_instrucciones(t_list* instrucciones) {
    list_destroy_and_destroy_elements(instrucciones, free);
}

void liberar_frames_tabla(t_tabla_de_paginas* tabla) {
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla_de_pagina* entrada = list_get(tabla->entradas, i);
        if (entrada == NULL) {
            continue;
        }
        if (entrada->siguiente_tabla != NULL) {
            // Si la entrada tiene una tabla siguiente, libera recursivamente
            liberar_frames_tabla(entrada->siguiente_tabla);
        }
        if (entrada->presente && entrada->nro_frame != UINT32_MAX) {
            // Si la entrada está presente y es un frame, libera el frame
            bitarray_clean_bit(memoria.bitmap_frames, entrada->nro_frame);
        }
        //free(entrada); // Se hace esto en el destruir_tabla
    }
   /* list_destroy(tabla->entradas); // Se hace esto en el destruir_tabla
    free(tabla);
    */
}

void destruir_tabla(t_tabla_de_paginas* tabla) {
    void _liberar_entrada(void* entrada) {
        t_entrada_tabla_de_pagina* e = (t_entrada_tabla_de_pagina*) entrada;
        if(e == NULL) {
            return; // Si la entrada es NULL, no hacemos nada
        }
        if (e->siguiente_tabla) {
            destruir_tabla(e->siguiente_tabla);
        }
        free(e);
    }
    list_destroy_and_destroy_elements(tabla->entradas, _liberar_entrada);
    free(tabla);    
}

void eliminar_proceso_de_lista(uint32_t pid) {
    for (int i = 0; i < list_size(memoria.tablas_por_proceso); i++) {
        t_tabla_proceso* p = list_get(memoria.tablas_por_proceso, i);
        if (p->pid == pid) {
            list_remove(memoria.tablas_por_proceso, i);
            continue;
        }
    }
}

void imprimir_metricas_proceso(t_metricas_proceso* metricas) {
    log_info(logger, "##PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",
         metricas->pid, 
         metricas->cantidad_accesos_a_tablas, 
         metricas->cantidad_instrucciones, 
         metricas->cantidad_bajadas_swap, 
         metricas->cantidad_subidas_memoria, 
         metricas->cantidad_lecturas, 
         metricas->cantidad_escrituras);
}

void leer_memoria_fisica(uint32_t frame, uint32_t offset, void* destino, size_t tamanio) {
    void* origen = memoria.memoria_principal + (frame * memoria.tamanio_frame) + offset;
    memcpy(destino, origen, tamanio);
}

void escribir_memoria_fisica(uint32_t frame, uint32_t offset, void* origen, size_t tamanio) {
    void* destino = memoria.memoria_principal + (frame * memoria.tamanio_frame) + offset;
    memcpy(destino, origen, tamanio);
}
t_tabla_proceso* buscar_tabla_proceso(uint32_t pid) {
    for (int i = 0; i < list_size(memoria.tablas_por_proceso); i++) {
        t_tabla_proceso* proceso = list_get(memoria.tablas_por_proceso, i);
        if (proceso->pid == pid) {
            return proceso;
        }
    }
    return NULL; // No se encontró el proceso
}

t_entrada_tabla_de_pagina* buscar_entrada_tabla(t_tabla_proceso* proceso, uint32_t nro_de_pagina) {

    uint32_t *indices = malloc(sizeof(uint32_t) * CANTIDAD_NIVELES);
    uint32_t pagina_aux = nro_de_pagina;

    for(int i=memoria.cantidad_niveles - 1; i >= 0; i--) {
        indices[i] = pagina_aux % memoria.entradas_por_tabla;
        pagina_aux /= memoria.entradas_por_tabla;
    }

    t_tabla_de_paginas* tabla_actual = proceso->tabla_raiz;

    for(int i = 0; i < memoria.cantidad_niveles-1; i++){
        t_entrada_tabla_de_pagina* entrada = list_get(tabla_actual->entradas, indices[i]);
        log_trace(logger, "Navegando al nivel %d de la tabla de páginas para PID %d, entrada: %d", i, proceso->pid, indices[i]);
        if (entrada == NULL || entrada->siguiente_tabla == NULL) {
            log_error(logger, "No se pudo navegar al nivel %d de la tabla de páginas para PID %d", i, proceso->pid);
            free(indices);
            return NULL;
        }
        tabla_actual = entrada->siguiente_tabla; // Navega a la siguiente tabla
    }
    t_entrada_tabla_de_pagina* entrada_final = list_get(tabla_actual->entradas, indices[CANTIDAD_NIVELES - 1]);
    if( !entrada_final) {
        log_error(logger,"Entrada final no encontrada en el ultimo nivel de la tabla de páginas para PID %d", proceso->pid);
        free(indices);
        return NULL;
    }
    proceso->metricas->cantidad_accesos_a_tablas += memoria.cantidad_niveles; // Incrementa el contador de accesos a tablas
    free(indices);
    return entrada_final; // Retorna la entrada de tabla de páginas final
}

bool escribir_con_dir_fisica(uint32_t pid, uint32_t direccionFisica, char* contenido){
    if (strlen(contenido) + get_offset(direccionFisica) > memoria.tamanio_frame) {
        log_error(logger, "Error: El contenido a escribir excede el tamaño del frame o de memoria, contenido: %s, offset: %d, frame: %d, tamanio_frame: %d", contenido, get_offset(direccionFisica), get_nro_frame(direccionFisica), memoria.tamanio_frame);
        return false;
    }
    t_tabla_proceso* proceso = buscar_tabla_proceso(pid); // Aumenta el contador de accesos a tablas
    if (!proceso) {
        log_error(logger, "Proceso no encontrado para PID %d", pid);
        return false;
    }
    escribir_memoria_fisica(get_nro_frame(direccionFisica), get_offset(direccionFisica), (void*) contenido, strlen(contenido)); // Llamada a la función que maneja la escritura en memoria
    log_trace(logger, "Escritura en memoria: PID %d, Dirección Física %d, frame: %d, offset: %d, Contenido: %s", pid, direccionFisica, get_nro_frame(direccionFisica), get_offset(direccionFisica), contenido);
    proceso->metricas->cantidad_escrituras++; // Incrementa el contador de escrituras
    
    return true; // Retorna true si la escritura fue exitosa
}

bool leer_con_dir_fisica(uint32_t pid, uint32_t direccionFisica, uint32_t tamanio, void* contenido){
    if (tamanio + get_offset(direccionFisica) > memoria.tamanio_frame || get_nro_frame(direccionFisica) >= memoria.cantidad_frames) { //Se tiene en cuenta que los frames se cuentan desde el 0
        log_error(logger, "Error: El contenido a leer excede el tamaño del frame o de memoria, tamanio_lectura: %d, offset: %d, frame: %d, tamanio_frame: %d", tamanio, get_offset(direccionFisica), get_nro_frame(direccionFisica), memoria.tamanio_frame);
        return false;
    }
    t_tabla_proceso* proceso = buscar_tabla_proceso(pid); // Aumenta el contador de accesos a tablas
    if (!proceso) {
        log_error(logger, "Proceso no encontrado para PID %d", pid);
        return false;
    }
    leer_memoria_fisica(get_nro_frame(direccionFisica), get_offset(direccionFisica), (void*) contenido, tamanio); // Llamada a la función que maneja la lectura en memoria
    log_trace(logger, "Lectura en memoria: PID %d, Dirección Física %d, frame: %d, offset: %d, Contenido: %s", pid, direccionFisica, get_nro_frame(direccionFisica), get_offset(direccionFisica), (char*)contenido);
    proceso->metricas->cantidad_lecturas++; // Incrementa el contador de lecturas
    return true;

}

bool actualizar_pagina(uint32_t pid, uint32_t direccionFisica, void* contenido, size_t tamanio) {
    if (tamanio + get_offset(direccionFisica) > memoria.tamanio_frame || get_nro_frame(direccionFisica) >= memoria.cantidad_frames) 
    { //Offset debe ser = 0 ya que estamos pasando una pagina completa
        log_error(logger, "Error: El contenido a actualizar es distinto del tamaño del frame o excede memoria, tamanio_actualizacion: %zu, offset: %d, frame: %d, tamanio_frame: %d", tamanio, get_offset(direccionFisica), get_nro_frame(direccionFisica), memoria.tamanio_frame);
        return false;
    }
    t_tabla_proceso* proceso = buscar_tabla_proceso(pid);
    if (!proceso) {
        log_error(logger, "Proceso no encontrado para PID %d", pid);
        return false;
    }
    escribir_memoria_fisica(get_nro_frame(direccionFisica), get_offset(direccionFisica), contenido, tamanio);
    log_trace(logger, "Actualización en memoria: PID %d, Dirección Física %d, frame: %d, offset: %d", pid, direccionFisica, get_nro_frame(direccionFisica), get_offset(direccionFisica));
    proceso->metricas->cantidad_escrituras++; // Incrementa el contador de escrituras
    return true;

}


uint32_t devolver_marco(uint32_t pid, uint32_t nro_pagina) {
    // Buscar la tabla de páginas del proceso
    t_tabla_proceso* proceso = buscar_tabla_proceso(pid);
    if (!proceso) {
        log_error(logger, "Proceso no encontrado para PID %d", pid);
        return UINT32_MAX;
    }
    t_entrada_tabla_de_pagina* entrada = buscar_entrada_tabla(proceso,nro_pagina);
    if (!entrada){
        log_error(logger, "Pagina no presente en la memoria para PID: %d Pagina: %d ",pid,nro_pagina);
        return UINT32_MAX;
    }
    return entrada->nro_frame;
}

uint32_t get_offset(uint32_t direccionFisica){
    return direccionFisica % memoria.tamanio_frame; // Asumiendo que la dirección física es un offset dentro de un frame
}

uint32_t get_nro_frame(uint32_t direccionFisica) {
    return floor(direccionFisica / memoria.tamanio_frame); // Asumiendo que la dirección física es un offset dentro de un frame
}

void hacer_memory_dump(uint32_t pid){
    log_info(logger, "PID: %d - Memory Dump solicitado", pid);
    t_tabla_proceso* proceso = buscar_tabla_proceso(pid);
    if (!proceso) {
        log_error(logger, "Proceso no encontrado para PID %d", pid);
        return;
    }

    //obtener TimeStamp
    time_t actual = time(NULL);
    struct tm *tm_info = localtime(&actual);
    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d_%H-%M-%S", tm_info);

    // Crear el nombre del archivo de dump
    char nombre_archivo[256];
    snprintf(nombre_archivo, sizeof(nombre_archivo), "%s/%d-%s.dmp", memoria.dump_path, pid, timestamp);

    FILE* archivo_dump = fopen(nombre_archivo, "w");
    if (!archivo_dump) {
        log_error(logger, "Error al crear el archivo de dump %s", nombre_archivo);
        return;
    }

    dump_recursivo(proceso->tabla_raiz, 0, memoria.cantidad_niveles-1, archivo_dump);
    fclose(archivo_dump);
    log_debug(logger, "Memory Dump completado para PID %d. Archivo guardado en: %s", pid, nombre_archivo);
}

void dump_recursivo(t_tabla_de_paginas* tabla, int nivel_actual, int nivel_final, FILE *dump){
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla_de_pagina* entrada = list_get(tabla->entradas, i);

        if (nivel_actual < nivel_final && entrada->siguiente_tabla != NULL) {
            dump_recursivo(entrada->siguiente_tabla, nivel_actual + 1, nivel_final, dump);
        } else if (entrada->presente) {
            uint32_t frame = entrada->nro_frame;
            void *direccion_fisica = memoria.memoria_principal + (frame * memoria.tamanio_frame);

            // Escribe el contenido del frame como texto (caracteres legibles)
            for (size_t j = 0; j < memoria.tamanio_frame; j++) {
                char c = ((char*)direccion_fisica)[j];
                if (isprint((unsigned char)c) || c == '\n' || c == '\r' || c == '\t') {
                    fputc(c, dump);
                } else {
                    fputc(' ', dump); // Caracter no imprimible
                }
            }
            fputc('\n', dump); // Separador entre frames
        }
    }
}

bool swap_out(t_tabla_proceso* proceso){
    t_proceso_en_swap* proceso_swap = malloc(sizeof(t_proceso_en_swap));
    proceso_swap->numBloques = list_create();
    proceso_swap->proceso = proceso;
    list_add(procesos_en_swap, proceso_swap);
    int i = 0;
    t_entrada_tabla_de_pagina* entrada;
    int cant_pags = ceil((float)proceso->tamanio/(float)memoria.tamanio_frame); // Cantidad de páginas que tiene el proceso
    for(i=0; i < cant_pags; i++) {
        entrada = buscar_entrada_tabla(proceso, i);
        if (entrada == NULL) {
            log_error(logger, "No se encontró entrada para PID %d y página %d", proceso->pid, i);
            abort();
        }
        else{
            if(!entrada->presente) {
                log_error(logger, "La pagina %d del PID %d no esta presente en memoria", i, proceso->pid);
                abort();
            }
            int numBloque = asignar_bloque_swap_libre(); // Asignar un bloque de swap libre
            if (numBloque == -1) {
                log_error(logger, "No hay bloques de swap libres para el PID %d", proceso->pid);
                abort();
            }
            void* contenido = malloc(memoria.tamanio_frame);
            if(!contenido) {
                log_error(logger, "No se pudo asignar memoria para el contenido de la página del PID %d", proceso->pid);
                abort();
            }
            leer_memoria_fisica(entrada->nro_frame, 0, contenido, memoria.tamanio_frame); // Leer el contenido de la página desde memoria física
            escribir_pagina_en_swap(numBloque, contenido); // Escribir la página en swap
            free(contenido); // Liberar el contenido temporal
            list_remove_element(memoria.tablas_por_proceso, proceso);
            int* numBloquePtr = malloc(sizeof(int));
            *numBloquePtr = numBloque; // Almacenar el número de bloque
            list_add(proceso_swap->numBloques, numBloquePtr);
            log_debug(logger, "Página %d del PID %d movida a swap en bloque %d", i, proceso->pid, numBloque);
        }
    }
    proceso->metricas->cantidad_bajadas_swap++;
    liberar_frames_tabla(proceso->tabla_raiz); // Liberar los frames de la tabla de páginas del proceso
    destruir_tabla(proceso->tabla_raiz); // Destruir la tabla de páginas
    log_debug(logger, "Proceso con PID %d ha sido movido a swap. Bloques asignados: %d", proceso->pid, list_size(proceso_swap->numBloques));
    return true;
}


bool swap_in(t_proceso_en_swap* proceso_swap) {
    t_tabla_proceso* proceso = proceso_swap->proceso;
    log_debug(logger, "Restaurando proceso con PID %d desde swap", proceso->pid);
    if(hay_frames_libres(list_size(proceso_swap->numBloques))) {
        proceso->tabla_raiz = crear_tabla_recursiva(0, memoria.cantidad_niveles-1,list_size(proceso_swap->numBloques)); // Crear una nueva tabla de páginas para el proceso
        
        for (int i = 0; i < list_size(proceso_swap->numBloques); i++) {
            t_entrada_tabla_de_pagina* entrada = buscar_entrada_tabla(proceso, i); // Aumenta el contador de accesos a tablas
            int numBloque = *(int*)list_get(proceso_swap->numBloques, i);
            void* contenido = malloc(memoria.tamanio_frame);
            if(!contenido) {
                log_error(logger, "No se pudo asignar memoria para el contenido de la página del PID %d", proceso->pid);
                return false;
            }
            leer_pagina_de_swap(numBloque, contenido); // Leer la página desde swap
            escribir_memoria_fisica(entrada->nro_frame, 0, contenido, memoria.tamanio_frame); // Escribir el contenido en memoria física
            liberar_bloque_swap(numBloque); // Liberar el bloque de swap
            free(contenido); // Liberar el contenido temporal
            entrada->presente = true; // Marcar la entrada como presente
        }
        proceso->metricas->cantidad_subidas_memoria++;
        log_debug(logger, "Proceso con PID %d restaurado desde swap. Frames asignados: %d", proceso->pid, list_size(proceso_swap->numBloques));
        list_add(memoria.tablas_por_proceso, proceso);
        return true; // Retornar true si se restauró correctamente
    }
    int frames_libres = 0;
    for(int i = 0; i < memoria.cantidad_frames; i++) {
        if (!bitarray_test_bit(memoria.bitmap_frames, i)) {
            frames_libres++;
        }
    }
    log_debug(logger, "hay %d frames libres, no se puede restaurar el proceso con PID %d, con cantidad de bloques %d y tamanio %d desde swap", frames_libres, proceso->pid, list_size(proceso_swap->numBloques), memoria.tamanio_frame);
    return false;
}

t_proceso_en_swap* buscar_proceso_en_swap(uint32_t pid) {
    for (int i = 0; i < list_size(procesos_en_swap); i++) {
        t_proceso_en_swap* proceso_swap = list_get(procesos_en_swap, i);
        if (proceso_swap->proceso->pid == pid) {
            return proceso_swap; // Proceso encontrado en swap
        }
    }
    return NULL; // Proceso no encontrado en swap
}