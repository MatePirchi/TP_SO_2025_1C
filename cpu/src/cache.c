#include "../include/cache.h"

t_list* cache;
int indice = 0;

void inicializar_cache(){
    cache = list_create();
    for(int i = 0; i < CPU_CFG->ENTRADAS_CACHE; i++) {
        t_entrada_cache* entrada = malloc(sizeof(t_entrada_cache));
        entrada->pagina = -1; // Indica que la entrada está vacía
        entrada->dirLogica = UINT32_MAX; // Inicializar dirección lógica
        entrada->contenido = NULL;
        entrada->m = false; // Modificado inicialmente como falso
        entrada->u = false; // Usado inicialmente como falso
        list_add(cache, entrada);
    }
    log_info(cpu_log, "Cache inicializada correctamente");
}

void guardar_y_limpiar_cache_en_memoria(int socket_memoria, int pid) {
    for(int i = 0; i < CPU_CFG->ENTRADAS_CACHE; i++) {
        t_entrada_cache* entrada = list_get(cache, i);
        if(entrada->m){
            actualizar_memoria(entrada, socket_memoria, pid);
            
        } else {
            log_debug(cpu_log, "Entrada de cache no modificada: Pagina %d", entrada->pagina);
        }
        limpiar_entrada_cache(entrada); // Limpiar la entrada después de guardarla
        
    }
}

void limpiar_entrada_cache(t_entrada_cache* entrada) {
    if(entrada->contenido != NULL) {
        free(entrada->contenido); // Liberar el contenido de la entrada
        entrada->contenido = NULL; // Asegurarse de que el contenido esté vacío
    }
    entrada->pagina = -1; // Marcar la entrada como vacía
    entrada->dirLogica = UINT32_MAX; // Inicializar dirección lógica
    entrada->m = false; // Reiniciar el estado de modificado
    entrada->u = false; // Reiniciar el estado de usado
}

//Retorna NULL si no se encuentra la entrada
t_entrada_cache* buscar_entrada_cache(int pagina) {
    for(int i = 0; i < list_size(cache); i++) {
        t_entrada_cache* actual = list_get(cache, i);
        if(actual->pagina == pagina) {
            return actual;
        }
    }
    return NULL; // No se encontró la entrada
}
//Retorna NULL si no se encuentra entrada libre
t_entrada_cache* buscar_entrada_cache_vacia() {
    for(int i = 0; i < list_size(cache); i++) {
        t_entrada_cache* actual = list_get(cache, i);
        if(actual->pagina == -1) {
            return actual;
        }
    }
    return NULL; // No se encontró la entrada
}

void escribir_cache(uint32_t dirLogica, void* contenido, size_t tamanio, int socket_memoria, int pid) {
    int pagina = get_nro_pagina(dirLogica); // Obtener el número de página de la dirección lógica
    int offset = get_desplazamiento(dirLogica); // Obtener el offset de la dirección física
    t_entrada_cache* entrada = buscar_entrada_cache(pagina);
    if(entrada != NULL) {
        log_info(cpu_log, "PID: %d - Cache Hit - Pagina:%d", pid, pagina);
        memcpy(entrada->contenido + offset, contenido, tamanio); // Copiar el nuevo contenido
        entrada->m = true; // Marcar como modificado
        entrada->u = true; // Marcar como usado
    } else {
        log_info(cpu_log, "PID: %d - Cache Miss - Pagina:%d", pid, pagina);
        entrada = traer_pag_a_cache(dirLogica, pagina,socket_memoria, pid); // Traer la página a la cache
        memcpy(entrada->contenido + offset, contenido, tamanio); // Copiar el nuevo contenido
        entrada->m = true; // Marcar como modificado
    }
    usleep(CPU_CFG->RETARDO_CACHE*1000); // Simular retardo de cache
}



char* leer_cache(uint32_t dirLogica, size_t tamanio, int socket_memoria, int pid) {
    void* contenido = malloc(tamanio + 1); // Reservar memoria para el contenido a leer
    memset(contenido, 0, tamanio + 1); // Inicializar el contenido a cero
    int pagina = get_nro_pagina(dirLogica); // Obtener el número de página de la dirección lógica
    int offset = get_desplazamiento(dirLogica); // Obtener el offset de la dirección física
    t_entrada_cache* entrada = buscar_entrada_cache(pagina);

    size_t max_leer = tamanio;
    if (offset + tamanio > tamanio_pagina_mem) {
        max_leer = tamanio_pagina_mem - offset; // Evitar leer fuera de la página
        log_warning(cpu_log, "Intento de leer fuera de los límites de la página. Ajustando tamaño de lectura a %zu bytes.", max_leer);
    }

    if(entrada != NULL) {
        log_info(cpu_log, "PID: %d - Cache Hit - Pagina:%d", pid, pagina);
        entrada->u = true; // Marcar como usado
        memcpy(contenido, entrada->contenido + offset, max_leer); // Copiar el contenido a la variable destino
    } else {
        log_info(cpu_log, "PID: %d - Cache Miss - Pagina:%d", pid, pagina);
        entrada = traer_pag_a_cache(dirLogica, pagina, socket_memoria, pid); // Traer la página a la cache
        memcpy(contenido, entrada->contenido + offset, max_leer); // Copiar el contenido a la variable destino
    }

    usleep(CPU_CFG->RETARDO_CACHE * 1000);
    ((char*)contenido)[max_leer] = '\0'; // Asegurar null-termination
    return (char*)contenido; // Retornar el contenido leído
}

//Busca la pagina en memoria y la trae a la cache, retorna la entrada de cache actualizada
t_entrada_cache* traer_pag_a_cache(uint32_t dirLogica, int pagina, int socket_memoria, int pid) {
    uint32_t dirFisicaPagina = get_direccion_fisica(dirLogica, pid, socket_memoria)-get_desplazamiento(dirLogica); // Calcular dirección física
    void* contenido_pag = pedir_pagina_a_mem(dirFisicaPagina, socket_memoria, pid); // Pedir la página a memoria
    t_entrada_cache* victima = buscar_entrada_cache_vacia();

    if(victima != NULL) {
        sobreescribir_entrada_cache(victima, pagina, contenido_pag, false, true); // Agregar una nueva entrada a la cache
    } else {
        bool esCLOCK =strcmp(CPU_CFG->REEMPLAZO_CACHE,"CLOCK") == 0;
        victima = reemplazo_cache(esCLOCK); // Elige una victima

        actualizar_memoria(victima, socket_memoria, pid);

        sobreescribir_entrada_cache(victima, pagina, contenido_pag, false, true); // Sobreescribir victima con info nueva
        log_info(cpu_log, "PID: %d - Cache Add - Pagina:%d", pid, pagina);
    }
    victima->dirLogica = dirLogica; // Actualizar dirección lógica
    free(contenido_pag); // Liberar la memoria del contenido de la página
    return victima; // Retorna la entrada de cache que se ha actualizado
}


void sobreescribir_entrada_cache(t_entrada_cache* victima, int pagina, void* contenido, bool m, bool u) {
    log_debug(cpu_log, "Sobreescribiendo entrada de cache de pagina %d", victima->pagina);
    
    limpiar_entrada_cache(victima); // Limpiar la entrada de la victima
    victima->pagina = pagina;
    victima->contenido = malloc(tamanio_pagina_mem);
    if(contenido == NULL) {
        log_warning(cpu_log, "Intentando sobreescribir contenido nulo en entrada de cache, no se escribiran datos");
    }else{
        memcpy(victima->contenido, contenido, tamanio_pagina_mem);
    }
    victima->m = m;
    victima->u = u;
}

t_entrada_cache* reemplazo_cache(bool esCLOCK) {
    if(esCLOCK) {
        return reemplazo_clock();
    } else {
        return reemplazo_clock_m();
    }
}

t_entrada_cache* reemplazo_clock() {
    while(true) {
        t_entrada_cache* entrada = list_get(cache, indice);
        indice = (indice + 1) % list_size(cache); // Avanza al siguiente índice circularmente

        if(entrada->u) {
            entrada->u = false; // Marca como no usada
        } else {
            log_debug(cpu_log, "Reemplazando entrada de cache para pagina %d", entrada->pagina);
            return entrada; // Retorna la entrada a reemplazar
        }
    }
}

t_entrada_cache* reemplazo_clock_m() {
    t_entrada_cache* entrada;
    for(int i = 0; i < 2; i++){ //Si luego de 2 vueltas no se encuentra una entrada, hubo un error
        for (int i = 0; i < list_size(cache); i++) {
            entrada = list_get(cache, indice);
            indice = (indice + 1) % list_size(cache); // Avanza al siguiente índice circularmente
    
            if(!entrada->u && !entrada->m) {
                log_debug(cpu_log, "Reemplazando entrada de cache para pagina %d", entrada->pagina);
                return entrada; // Retorna la entrada a reemplazar
            } 
        }
        for (int i = 0; i < list_size(cache); i++) {
            entrada = list_get(cache, indice);
            indice = (indice + 1) % list_size(cache); // Avanza al siguiente índice circularmente
            
            if(!entrada->u && entrada->m) {
                log_debug(cpu_log, "Reemplazando entrada de cache para pagina %d", entrada->pagina);
                return entrada; // Retorna la entrada a reemplazar
            }
            else{
                entrada->u = false; // Marca como no usada
            } 
        }
        
    }
    log_error(cpu_log, "No se encontró una entrada de cache para reemplazar, se sigue con la primera entrada");
    return list_get(cache, 0); // No se encontró una entrada para reemplazar
    
}

void* pedir_pagina_a_mem(uint32_t dirFisica, int socket_memoria, int pid) {
    t_buffer* bufferEnvio = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(bufferEnvio, pid); // Agregar el PID del proceso
    agregar_uint32_a_buffer(bufferEnvio, dirFisica); // Agregar la dirección física
    crear_paquete_y_enviar(bufferEnvio, socket_memoria, PEDIR_PAGINA); // Enviar el pedido de página a memoria
    destruir_buffer(bufferEnvio); // Liberar el buffer

    if(recibir_cop(socket_memoria)!= OK){
        log_error(cpu_log, "Error al pedir página a memoria para dirección lógica %u", dirFisica);
        return NULL;
    }
    t_buffer* bufferRecibido;
    if(!recibir_buffer(socket_memoria, &bufferRecibido)){
        log_error(cpu_log, "Error al recibir buffer de memoria para dirección lógica %u", dirFisica);
        return NULL;
    }
    void* contenido_pagina = malloc(bufferRecibido->size);
    memcpy(contenido_pagina, bufferRecibido->stream, bufferRecibido->size); // Copiar
    destruir_buffer(bufferRecibido); // Liberar el buffer
    return contenido_pagina; // Retorna el contenido de la página
}

void actualizar_memoria(t_entrada_cache* entrada, int socket_memoria, int pid) {
    if(entrada->m) {
        uint32_t dirFisicaPagina = get_direccion_fisica(entrada->dirLogica, pid, socket_memoria)-get_desplazamiento(entrada->dirLogica); // Obtener dirección física
        t_buffer* buffer = crear_buffer(sizeof(uint32_t)*2 + tamanio_pagina_mem);
        agregar_uint32_a_buffer(buffer, pid); // Agregar la página a actualizar
        agregar_uint32_a_buffer(buffer, dirFisicaPagina); // Agregar la direccion física de la página
        agregar_a_buffer(buffer, entrada->contenido, tamanio_pagina_mem); // Agregar el contenido de la página
        crear_paquete_y_enviar(buffer, socket_memoria, ACTUALIZAR_MEM);
        destruir_buffer(buffer); // Liberar el buffer
        if(recibir_cop(socket_memoria)!= OK){
            log_error(cpu_log, "Error al actualizar memoria para página %d", entrada->pagina);
            return;
        }
        log_info(cpu_log, "PID: %d - Memory Update - Página: %d - Frame: %f", pid, get_nro_pagina(entrada->dirLogica), floor((float)dirFisicaPagina/(float)tamanio_pagina_mem));
        return;
    }
    return;
}