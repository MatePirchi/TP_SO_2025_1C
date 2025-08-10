#include "../include/respuestas_a_cpu.h"
#include "../include/manejo_memoria.h"
extern t_log* logger;

void retornar_instruccion(int socket_cpu) {
    uint32_t pid, pc;
    recibir_pedido_instr(socket_cpu, &pid, &pc);
    t_tabla_proceso* proceso =  buscar_tabla_proceso(pid);
    enviar_instruccion(socket_cpu, list_get(proceso->instrucciones, pc));
    log_info(logger, "## PID: %d - Obtener Instruccion: %d - Instruccion: %s", pid, pc, (char*)list_get(proceso->instrucciones, pc));
    log_trace(logger, "Instrucción para PID %d y PC %d: %s", pid, pc, (char*)list_get(proceso->instrucciones, pc));
    proceso->metricas->cantidad_instrucciones++; // Incrementa el contador de instrucciones
}



void recibir_pedido_instr(int socket_cpu, uint32_t* pid, uint32_t* pc) {
    t_buffer* buffer = NULL;
    if(!recibir_buffer(socket_cpu, &buffer)){
        log_error(logger, "Fallo al recibir la instrucción del proceso");
        return;
    }
    // Deserializar la instrucción
    deserializar_pedido_instr(buffer, pid, pc);
    destruir_buffer(buffer);
}

void deserializar_pedido_instr(t_buffer* buffer, uint32_t* pid, uint32_t* pc) {
    // Deserializar el PID y el PC
    leer_uint32(buffer, pid);
    leer_uint32(buffer, pc);
}

void enviar_instruccion(int socket_cpu, char* instruccion) {
    enviar_string(instruccion, socket_cpu, RETORNAR_INSTRUCCION); // Enviar la instrucción a la CPU
    log_debug(logger, "Instrucción enviada a CPU: %s", instruccion);
}

void retornar_marco_a_mmu(int fd_cpu){
    uint32_t nro_pagina, pid;
    t_buffer* buffer;
    recibir_buffer(fd_cpu, &buffer);
    leer_uint32(buffer, &pid);
    leer_uint32(buffer, &nro_pagina);
    uint32_t nro_marco = devolver_marco(pid, nro_pagina);
    if(nro_marco == UINT32_MAX && memoria.cantidad_frames < UINT32_MAX) {
        log_error(logger, "No se pudo devolver el marco para PID %d y página %d", pid, nro_pagina);
        send_codigo_op(fd_cpu, BAD_PID); // Enviamos error a la CPU
        destruir_buffer(buffer);
        return;
    }
    destruir_buffer(buffer);
    log_debug(logger, "Retornando marco %d para PID %d y página %d a la MMU", nro_marco, pid, nro_pagina);
    enviar_numero(fd_cpu, nro_marco, OK); // Enviamos el marco a la MMU
}

void pedido_escritura_memoria(int socket_cpu) {
    t_buffer* buffer;
    recibir_buffer(socket_cpu, &buffer);

    uint32_t pid, direccionFisica;
    char* contenido;
    leer_uint32(buffer, &pid);
    leer_uint32(buffer, &direccionFisica);
    leer_string(buffer, &contenido);
    destruir_buffer(buffer);
    log_trace(logger, "Pedido de escritura en memoria recibido para PID %d en dirección %d con contenido: %s", pid, direccionFisica, contenido);
    
    if(!escribir_con_dir_fisica(pid, direccionFisica, contenido)){
        send_codigo_op(socket_cpu, NO_MEMORY); // Enviamos error a la CPU
        free(contenido);
        return;
    }
    log_info(logger, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %lu", pid, direccionFisica, strlen(contenido));
    free(contenido);
    send_codigo_op(socket_cpu, OK); // Enviamos OK a la CPU
}

void pedido_lectura_memoria(int socket_cpu) {
    t_buffer* buffer;
    recibir_buffer(socket_cpu, &buffer);

    uint32_t pid, direccionFisica, tamanio;
    leer_uint32(buffer, &pid);
    leer_uint32(buffer, &direccionFisica);
    leer_uint32(buffer, &tamanio);
    destruir_buffer(buffer);
    log_trace(logger, "Pedido de lectura en memoria recibido para PID %d en dirección %d con tamaño: %d", pid, direccionFisica, tamanio);
    void* contenido = malloc((tamanio + 1) * sizeof(char)); // Asignar memoria para el contenido a leer (+1 para null terminator)
    memset(contenido, 0, (tamanio + 1) * sizeof(char)); // Inicializar la memoria a cero
    
    if(!leer_con_dir_fisica(pid, direccionFisica, tamanio, contenido)){
        send_codigo_op(socket_cpu, NO_MEMORY); // Enviamos error a la CPU
        free(contenido);
        return;
    }
    ((char*)contenido)[tamanio] = '\0'; // Asegurar null-termination
    log_info(logger, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, direccionFisica, tamanio);
    enviar_string((char*)contenido, socket_cpu, OK); // Enviar el contenido leído a la CPU
    log_trace(logger, "Contenido leído de memoria para PID %d en dirección %d: %s", pid, direccionFisica, (char*)contenido);
    free(contenido);
}

void pedido_devolver_pagina(int socket_cpu) {
    t_buffer* bufferRecibido;
    recibir_buffer(socket_cpu, &bufferRecibido);
    uint32_t pid, direccionFisica;
    leer_uint32(bufferRecibido, &pid); // Recibir el PID del proceso
    leer_uint32(bufferRecibido, &direccionFisica);
    destruir_buffer(bufferRecibido);

    void* contenido = malloc(memoria.tamanio_frame); // Asignar memoria para el contenido a leer
    memset(contenido, 0, memoria.tamanio_frame); // Inicializar la memoria a cero
    if(!leer_con_dir_fisica(pid, direccionFisica, memoria.tamanio_frame, contenido)){
        send_codigo_op(socket_cpu, NO_MEMORY); // Enviamos error a la CPU
        free(contenido);
        return;
    }

    t_buffer* bufferEnvio = crear_buffer(memoria.tamanio_frame);
    agregar_a_buffer(bufferEnvio, contenido, memoria.tamanio_frame); // Agregar el contenido
    crear_paquete_y_enviar(bufferEnvio, socket_cpu, OK); // Enviar el contenido
    destruir_buffer(bufferEnvio); // Liberar memoria del buffer

    free(contenido); // Liberar memoria del contenido

    log_debug(logger, "Pedido de devolver página recibido para dirección %d", direccionFisica);
}

void pedido_actualizacion_memoria(int socket_cpu) {
    t_buffer* buffer;
    recibir_buffer(socket_cpu, &buffer);

    uint32_t direccionFisica, pid;
    void* contenido = malloc(memoria.tamanio_frame); // Asignar memoria para el contenido a actualizar
    leer_uint32(buffer, &pid); // Recibir el PID del proceso
    leer_uint32(buffer, &direccionFisica);
    leer_buffer(buffer, contenido, memoria.tamanio_frame); // Leer el contenido del buffer
    destruir_buffer(buffer);

    if(!actualizar_pagina(pid, direccionFisica, contenido, memoria.tamanio_frame)) {
        send_codigo_op(socket_cpu, NO_MEMORY); // Enviamos error a la CPU
        free(contenido);
        return;
    }
    free(contenido);
    send_codigo_op(socket_cpu, OK); // Enviamos OK a la CPU
}

void pedido_memory_dump(int socket_cpu) {
    uint32_t pid = recibir_numero(socket_cpu);
    hacer_memory_dump(pid); // Hacer el dump de memoria del proceso
}

void pedido_swap_out(int socket_cpu){
    int pid = recibir_numero(socket_cpu);
    t_tabla_proceso* tabla = buscar_tabla_proceso(pid); // Verificar si el PID es válido
    if (!tabla) {
        log_error(logger, "PID %d no encontrado para swap out", pid);
        send_codigo_op(socket_cpu, BAD_PID);
        return;
    }
    if(!swap_out(tabla)){
        log_error(logger, "Error al realizar swap out para PID %d", pid);
        send_codigo_op(socket_cpu, BAD_PID);
        return;
    }
    send_codigo_op(socket_cpu, OK); // Enviar OK a la CPU
}

void pedido_swap_in(int socket_cpu) {
    int pid = recibir_numero(socket_cpu);
    t_proceso_en_swap* proceso_swap = buscar_proceso_en_swap(pid); // Buscar el proceso en swap
    if (!proceso_swap) {
        log_error(logger, "PID %d no encontrado en swap", pid);
        send_codigo_op(socket_cpu, BAD_PID);
        return;
    }
    if(!swap_in(proceso_swap)){
        log_debug(logger, "Memoria llena, no se pudo cargar PID %d a memoria principal", pid);
        send_codigo_op(socket_cpu, NO_MEMORY);
        return;
    }
    send_codigo_op(socket_cpu, OK); // Enviar OK a la CPU
}