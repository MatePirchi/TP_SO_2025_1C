#include "../include/recibir_proc.h"
extern t_log* logger;


bool recibir_proceso(int clienteSocket){
    uint32_t pid;
    uint32_t tamanio;  
    char* pathPseudocodigo = NULL;

    t_buffer* buffer = NULL;
    if (!recibir_buffer(clienteSocket, &buffer)) {
        log_error(logger, "Error al recibir el buffer del proceso" );
        return false;
    }

    // Deserializar el PCB
    leer_uint32(buffer, &pid);
    leer_uint32(buffer, &tamanio); 
    leer_string(buffer, &pathPseudocodigo);
    destruir_buffer(buffer);

    log_trace(logger, "Recibido PCB con PID: %d y tamaño: %d y path %s", pid, tamanio, pathPseudocodigo);

    //Cantidad de pagina que se necesitan
    uint32_t cantidad_paginas =  ceil((float)tamanio/(float)memoria.tamanio_frame);
    if (hay_frames_libres(cantidad_paginas) == 0){
        log_debug(logger, "No hay suficiente espacio para el proceso con PID %d y tamanio %d", pid, tamanio);
        send_codigo_op(clienteSocket, NO_MEMORY); // Enviar respuesta de error al cliente
        free(pathPseudocodigo);
        return true;
    }
    log_debug(logger, "Hay suficiente espacio para el proceso con PID %d y tamanio %d, con %d paginas", pid, tamanio, cantidad_paginas);

    t_tabla_proceso* tabla = crear_tabla_de_paginas(pid, cantidad_paginas);

    if (!tabla) {
        log_error(logger, "Error al crear la tabla de páginas para el proceso con PID %d", pid);
        send_codigo_op(clienteSocket, NO_MEMORY); // Enviar respuesta de error al cliente
        free(pathPseudocodigo);
        return false;
    }

    tabla->tamanio = tamanio; // Asignar el tamaño de memoria al proceso

    if (!cargar_instrucciones_a_memoria(tabla,pathPseudocodigo)) {
        log_error(logger, "Error al cargar las instrucciones del proceso con PID %d", pid);
        finalizar_proceso(pid); // Finalizar el proceso si no se pudo cargar correctamente
        eliminar_proceso_de_lista(pid); // Eliminar el proceso de la lista
        send_codigo_op(clienteSocket, NO_MEMORY); // Enviar respuesta de error al cliente
        free(pathPseudocodigo);
        return false;
    }

    log_info(logger, "## PID: %d - Proceso Creado - Tamaño: %d", pid, tamanio);
    send_codigo_op(clienteSocket, OK); // Enviar respuesta de OK al cliente
    free(pathPseudocodigo);
    return true;
}

bool cargar_instrucciones_a_memoria(t_tabla_proceso* proceso, char* path_pseudocodigo) {  
    
    FILE *archivo = fopen(path_pseudocodigo, "r"); 

    if (!archivo) {
        log_error(logger, "Error al abrir el archivo de pseudocódigo: %s ", path_pseudocodigo);
        return false;
    }


    char* instruccion = NULL;
    size_t len = 0;
    int i = 0;

    while(getline(&instruccion, &len, archivo) != -1) {
        instruccion[strcspn(instruccion, "\n")] = '\0'; // Eliminar el salto de línea
        log_trace(logger, " ---Instruccion %d => %s", i, instruccion);
        list_add(proceso->instrucciones, strdup(instruccion));
        i++;
    }
    free(instruccion);
    fclose(archivo);
    log_debug(logger, "Instrucciones del proceso con PID %d cargadas en memoria", proceso->pid);
    return true;
}
