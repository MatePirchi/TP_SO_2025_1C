#include "../include/init_memoria.h"


t_config* cfg;
t_memoria memoria;
void* memoria_principal;
uint32_t CANTIDAD_NIVELES;
uint32_t ENTRADAS_POR_TABLA;
char* bitmap_data;

////// funciones
void cerrar_programa() {
    log_debug(logger, "Finalizando programa...");


    for (int i = 0; i < list_size(memoria.tablas_por_proceso); i++) {
        t_tabla_proceso* proceso = list_get(memoria.tablas_por_proceso, i);
        liberar_tabla_recursiva(proceso->tabla_raiz);
        list_destroy(proceso->instrucciones); // si se usa
        free(proceso->metricas);
        free(proceso);
    }
    list_destroy(memoria.tablas_por_proceso);


    bitarray_destroy(memoria.bitmap_frames);
    free(bitmap_data); // liberar el buffer del bitmap

    log_destroy(logger);

    free(memoria.path_swapfile);
    free(memoria.log_level);
    free(memoria.dump_path);

    free(memoria_principal);
}

void inicializar_memoria(char* ruta_configuracion, bool mostrar_consola) {
    cfg = config_create(ruta_configuracion);
    if (cfg == NULL) {
        fprintf(stderr, "No se pudo cargar el archivo de configuracion");
        exit(EXIT_FAILURE);
    }

    char *properties[] = {
        "PUERTO_ESCUCHA",
        "TAM_MEMORIA",
        "TAM_PAGINA",
        "ENTRADAS_POR_TABLA",
        "CANTIDAD_NIVELES",
        "RETARDO_MEMORIA",
        "PATH_SWAPFILE",
        "RETARDO_SWAP",
        "LOG_LEVEL",
        "DUMP_PATH",
        NULL
    };

    // Verificar si faltan propiedades
    if (!config_has_all_properties(cfg, properties)) {
        fprintf(stderr, "Propiedades faltantes en el archivo de configuracion\n");
        config_destroy(cfg);
        exit(EXIT_FAILURE);
    }

    memoria.puerto_escucha = config_get_int_value(cfg, "PUERTO_ESCUCHA");
    memoria.tamanio_memoria = config_get_int_value(cfg, "TAM_MEMORIA");
    memoria.tamanio_frame = config_get_int_value(cfg, "TAM_PAGINA");
    memoria.entradas_por_tabla = config_get_int_value(cfg, "ENTRADAS_POR_TABLA");
    memoria.cantidad_niveles = config_get_int_value(cfg, "CANTIDAD_NIVELES");
    memoria.retardo_memoria = config_get_int_value(cfg, "RETARDO_MEMORIA");
    memoria.path_swapfile = strdup(config_get_string_value(cfg, "PATH_SWAPFILE"));
    memoria.retardo_swap = config_get_int_value(cfg, "RETARDO_SWAP");
    memoria.log_level = strdup(config_get_string_value(cfg, "LOG_LEVEL"));
    memoria.dump_path = strdup(config_get_string_value(cfg, "DUMP_PATH"));

    inicializar_logger(string_a_log_level(memoria.log_level), mostrar_consola);

    memoria.cantidad_frames = memoria.tamanio_memoria / memoria.tamanio_frame;
    memoria.memoria_principal = malloc(memoria.tamanio_memoria);
    if (memoria.memoria_principal == NULL) {
        log_error(logger, "No se pudo asignar memoria principal");
        config_destroy(cfg);
        exit(EXIT_FAILURE);
    }
    memoria.tablas_por_proceso = list_create();

    size_t tamanio_bitmap = memoria.cantidad_frames / 8 + (memoria.cantidad_frames % 8 != 0);
    bitmap_data = malloc(tamanio_bitmap);
    if (bitmap_data == NULL) {
        log_error(logger, "No se pudo asignar memoria para el bitmap");
        free(memoria.memoria_principal);
        config_destroy(cfg);
        exit(EXIT_FAILURE);
    }
    memset(bitmap_data, 0, tamanio_bitmap); // Inicializar el bitmap a cero
    memoria.bitmap_frames = bitarray_create_with_mode(bitmap_data, tamanio_bitmap, MSB_FIRST);
    memset(memoria.memoria_principal, 0, memoria.tamanio_memoria); // Inicializar la memoria a cero

    CANTIDAD_NIVELES = memoria.cantidad_niveles;
    ENTRADAS_POR_TABLA = memoria.entradas_por_tabla;

    log_debug(logger, "Memoria inicializada correctamente: %u bytes, %u frames de %u bytes cada uno",
            memoria.tamanio_memoria, memoria.cantidad_frames, memoria.tamanio_frame);
}

t_log_level nivel_log(char* log_level) {
    if (strcmp(log_level, "DEBUG") == 0) {
        return LOG_LEVEL_DEBUG;
    } else if (strcmp(log_level, "INFO") == 0) {
        return LOG_LEVEL_INFO;
    } else if (strcmp(log_level, "ERROR") == 0) {
        return LOG_LEVEL_ERROR;
    } else {
        return LOG_LEVEL_INFO;
    }
}


t_tabla_de_paginas* crear_tabla_recursiva(int nivel_actual, int nivel_final, uint32_t cantidad_paginas) {
    
    t_tabla_de_paginas* tabla = malloc(sizeof(t_tabla_de_paginas));
    if (!tabla) {
        log_error(logger, "Fallo al asignar memoria para tabla");
        return NULL;
    }
    tabla->entradas = list_create();

    //Cuantas paginas puede asignar cada entrada a partir del siguiente nivel
    int max_paginas_por_entrada = pow(memoria.entradas_por_tabla, (nivel_final-nivel_actual));
    if(max_paginas_por_entrada <= 0) {
        max_paginas_por_entrada = 1;
    }
    //cantidad de entradas que tendran todos los frames reservados
    int cantidad_entradas_llenas = floor((float)cantidad_paginas / (float)max_paginas_por_entrada);

    //Cuantos frames hay que reservar en la entrada no llena
    int pags_en_entrada_nollena = cantidad_paginas % max_paginas_por_entrada;
    log_trace(logger, "Nivel %d/%d - Cantidad de paginas: %d - Max paginas por entrada: %d - Cantidad entradas llenas: %d - Paginas en entrada no llena: %d",
            nivel_actual, nivel_final, cantidad_paginas, max_paginas_por_entrada, cantidad_entradas_llenas, pags_en_entrada_nollena);
    for (int i = 0; i < memoria.entradas_por_tabla; i++) {
        t_entrada_tabla_de_pagina* entrada = malloc(sizeof(t_entrada_tabla_de_pagina));
        //entrada->modificado = false; No hay reemplazo de paginas, asi que el bit de modificado y el de uso no sirven
        //entrada->uso = false;
        if (!entrada) {
            log_error(logger, "Fallo al asignar memoria para entrada");
            liberar_tabla_recursiva(tabla);
            return NULL;
        }

        if (nivel_actual < nivel_final) {
            int cant_paginas_en_entrada = max_paginas_por_entrada;
            if( i == cantidad_entradas_llenas) { //Si es la entrada no llena
                cant_paginas_en_entrada = pags_en_entrada_nollena;
            } 
            else if (i > cantidad_entradas_llenas) { //Que no se cree la estructura si no hay paginas que asignar?
                cant_paginas_en_entrada = 0; // No hay más páginas que asignar
            }

            if (cant_paginas_en_entrada == 0) {
                free(entrada);
                break; // No más páginas para asignar, salimos del ciclo
            }
            log_trace(logger, "Estando en nivel %d/%d Creando tabla en nivel %d para entrada %d", nivel_actual, nivel_final, nivel_actual + 1, i);

            entrada->siguiente_tabla = crear_tabla_recursiva(nivel_actual + 1, nivel_final, cant_paginas_en_entrada);
            if (!entrada->siguiente_tabla) {
                log_error(logger, "Fallo al crear tabla recursiva en nivel %d", nivel_actual + 1);
                free(entrada);
                liberar_tabla_recursiva(tabla);
                return NULL;
            }
            entrada->nro_frame = UINT32_MAX; // No es un frame, es una tabla
            entrada->presente = false; // No está presente en memoria

        } else {
            if( i < cantidad_paginas) { //Si aun quedan paginas por asignar
                int frame_libre = buscar_frame_libre();
                if (frame_libre == -1) {
                    log_error(logger, "No hay frames libres.");
                    free(entrada);
                    liberar_tabla_recursiva(tabla);
                    return NULL;
                }
                bitarray_set_bit(memoria.bitmap_frames, frame_libre);
                entrada->nro_frame = frame_libre;
                entrada->siguiente_tabla = NULL;
                entrada->presente = true; // Está presente en memoria
            }
            else{
                free(entrada);
                break; // No hay más páginas, terminamos el ciclo
            }
        }

        list_add(tabla->entradas, entrada);
    }



    return tabla;
}

t_tabla_proceso* crear_tabla_de_paginas(uint32_t pid, uint32_t cant_paginas) {
    t_tabla_proceso* tabla_proceso = malloc(sizeof(t_tabla_proceso));
    tabla_proceso->pid = pid;
    tabla_proceso->instrucciones = list_create(); // Inicializar la lista de instrucciones
    tabla_proceso->tabla_raiz = crear_tabla_recursiva(0, memoria.cantidad_niveles-1, cant_paginas);
    tabla_proceso->metricas = malloc(sizeof(t_metricas_proceso));
    memset(tabla_proceso->metricas, 0, sizeof(t_metricas_proceso)); // Inicializar métricas a cero

    list_add(memoria.tablas_por_proceso, tabla_proceso);
    return tabla_proceso;
}


int buscar_frame_libre() {
    for (int i = 0; i <  memoria.cantidad_frames; i++) {
        if (!bitarray_test_bit(memoria.bitmap_frames, i)) {
            return i;
        }
    }
    return -1;
}

void liberar_tabla_recursiva(t_tabla_de_paginas* tabla) {
    if (!tabla) return;

    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla_de_pagina* entrada = list_get(tabla->entradas, i);
        if (entrada) {
            if (entrada->siguiente_tabla) {
                liberar_tabla_recursiva(entrada->siguiente_tabla);
            }
            free(entrada);
        }
    }

    list_destroy(tabla->entradas);  // ya liberaste los elementos
    free(tabla);
}