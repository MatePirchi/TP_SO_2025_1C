#include "../include/ciclo_instrucciones.h"
// Puede ser PLANIF o IO o DUMP o EXIT 
uint32_t pid;
uint32_t pc;
int socket_memoria, socket_dispatch, socket_interrupt;
sem_t smfInterrpt; // Semáforo booleano que indica si hay una interrupción pendiente
char* mot_des;



void cargar_sockets(int fd_memoria, int fd_dispatch, int fd_interrupt) {
    socket_memoria = fd_memoria;
    socket_dispatch = fd_dispatch;
    socket_interrupt = fd_interrupt;
}

void ejecutar_ciclo_de_instrucciones() {
    bool hubo_desalojo = false;
    do{
        //Fetch
        log_info(cpu_log, "## PID: %d - FETCH - Program Counter: %d", pid, pc);
        char *instruccion = fetch();
        if (!instruccion) {
            log_error(cpu_log, "No se pudo obtener la instrucción. Abortando ejecución del proceso %d", pid);
            break;
        }
        
        log_debug(cpu_log, "Instrucción obtenida: %s, iniciando DECODE", instruccion);
        t_instr_decodeada* instr_decod = decode(instruccion);
        log_debug(cpu_log, "Instrucción decodificada, tipo: %d, cant args:%d, procediendo a ejecutar...", instr_decod->tipo, list_size(instr_decod->args));

        char *mot_desEjec = ejecutar_instruccion(instr_decod);
        log_debug(cpu_log, "Instrucción ejecutada, retorno motivo de desalojo: %s", mot_desEjec[0] == '$' ? "Ninguno" : mot_desEjec);

        hubo_desalojo = check_interrupt(mot_desEjec);

        list_destroy_and_destroy_elements(instr_decod->args, free);
        free(instr_decod);
        free(instruccion);

        free(mot_desEjec); // Liberar el motivo de desalojo

    }while (!hubo_desalojo);

}

char* fetch(){
    t_buffer* buffer = crear_buffer(sizeof(uint32_t) * 2);
    
    // Agregar PID y PC
    serializar_pedido_instruccion(buffer);

    crear_paquete_y_enviar(buffer, socket_memoria, SOLICITAR_INSTRUCCION);
    destruir_buffer(buffer);

    char* instruccion = NULL;

    recibir_instruccion(&instruccion);

    return instruccion;
}

t_instr_decodeada* decode(char* instruccion) {
    t_instr_decodeada* instr = malloc(sizeof(t_instr_decodeada));
    instr->args = list_create();

    char** tokens = string_split(instruccion, " ");
    instr->tipo = obtener_tipo_instruccion(tokens[0]);

    for (int i = 1; tokens[i] != NULL; i++) {
        list_add(instr->args, tokens[i]);
    }
    
    free(tokens[0]);  // liberar el primer token (la instrucción)
    free(tokens);     // liberar el array de punteros

    return instr;
}
char* ejecutar_instruccion(t_instr_decodeada* instr) {
    char* motivo_desalojo = malloc(5); // Reservamos espacio suficiente para cualquier motivo
    motivo_desalojo[0] = '$';           // Valor por defecto que indica "sin desalojo"
    motivo_desalojo[1] = '\0';
    char* arg0;
    char* arg1;
    switch (instr->tipo) {
        case NOOP:
            log_info(cpu_log, "## PID: %d - Ejecutando: NOOP", pid);
            //No hace nada ._.
            break;
        case WRITE:
            arg0 = list_get(instr->args, 0);
            arg1 = list_get(instr->args, 1);
            log_info(cpu_log, "## PID: %d - Ejecutando: WRITE - %s %s", pid, arg0, arg1);
            write_mem(atoi(arg0), arg1);
            break;
        case READ:
            arg0 = list_get(instr->args, 0);
            arg1 = list_get(instr->args, 1);
            log_info(cpu_log, "## PID: %d - Ejecutando: READ - %s %s", pid, arg0, arg1);
            read_mem(atoi(arg0), atoi(arg1));
            break;
        case GOTO:
            arg0 = list_get(instr->args, 0);
            log_info(cpu_log, "## PID: %d - Ejecutando: GOTO - %s", pid, arg0);
            go_to(atoi(arg0));
            break;
        case IO:
            strcpy(motivo_desalojo, "IO\0");
            arg0 = list_get(instr->args, 0);
            arg1 = list_get(instr->args, 1);
            log_info(cpu_log, "## PID: %d - Ejecutando: IO - %s %s", pid, arg0, arg1);
            io(arg0, atoi(arg1));
            break;
        case INIT_PROC:
            arg0 = list_get(instr->args, 0);
            arg1 = list_get(instr->args, 1);
            log_info(cpu_log, "## PID: %d - Ejecutando: INIT_PROC - %s %s", pid, arg0, arg1);
            init_proc(arg0, atoi(arg1));
            break;
        case DUMP_MEMORY:
            strcpy(motivo_desalojo, "DUMP\0");
            log_info(cpu_log, "## PID: %d - Ejecutando: DUMP_MEMORY", pid);
            dump_memory();
            break;
        case EXIT:
            strcpy(motivo_desalojo, "EXIT\0");
            log_info(cpu_log, "## PID: %d - Ejecutando: EXIT", pid);
            exit_proc();
            break;
    }
    if (instr->tipo != GOTO){
        pc++;
    }
    return motivo_desalojo; // Retorna el motivo de desalojo, o '$' si no hubo
}

//Retorna true si no hubo interrupcion y se sigue ejecutando el proceso
bool check_interrupt(char* mot_desEjec) {
    if (mot_desEjec[0] != '$') {
        // Si hubo un motivo de desalojo, se debe desalojar el proceso
        sem_wait(&smfInterrpt); // Esperar a que haya interrupción pendiente
        if(strcmp(mot_desEjec, mot_des) != 0) {
            log_warning(cpu_log, "Motivo de desalojo (de CPU) no coincide con el motivo de interrupción (de Kernel): %s != %s, se asumira que el correcto es el enviado por kernel", mot_desEjec, mot_des);
        }
        desalojar_proceso(mot_des);
        send_codigo_op(socket_interrupt, OK);
        log_debug(cpu_log, "Desalojo del proceso %d por motivo: %s", pid, mot_des);
        return true;
    }
    else if(sem_trywait(&smfInterrpt) == 0) {//Si no hubo motivo de desalojo, pero hay una interrupción pendiente, entonces es un desalojo por PLANIF
        if(strcmp("PLANIF", mot_des) != 0) {
            log_warning(cpu_log, "Motivo de desalojo (de CPU) no coincide con el motivo de interrupción (de Kernel): PLANIF != %s, se asumira que el correcto es el enviado por kernel", mot_des);
        }
        desalojar_proceso("PLANIF");
        send_codigo_op(socket_interrupt, OK);
        log_debug(cpu_log, "Desalojo del proceso %d por PLANIF", pid);
        return true;
    }
    return false;
}

void desalojar_proceso(char* motivo_desalojo) {
    guardar_y_limpiar_cache_en_memoria(socket_memoria, pid); // Guardar cache en memoria antes de desalojar
    limpiar_tlb(); // Limpiar TLB antes de desalojar
    t_buffer* buffer = crear_buffer(sizeof(uint32_t)*2+ sizeofStringAEnviar(motivo_desalojo));
    agregar_uint32_a_buffer(buffer, pid);
    agregar_uint32_a_buffer(buffer, pc);
    agregar_string_a_buffer(buffer, motivo_desalojo);
    crear_paquete_y_enviar(buffer, socket_dispatch, INTERRUPCION);
    destruir_buffer(buffer);
}

tipo_instruccion obtener_tipo_instruccion(char* instruccion) {
    if (strcmp(instruccion, "NOOP") == 0) return NOOP;
    if (strcmp(instruccion, "WRITE") == 0) return WRITE;
    if (strcmp(instruccion, "READ") == 0) return READ;
    if (strcmp(instruccion, "GOTO") == 0) return GOTO;
    if (strcmp(instruccion, "IO") == 0) return IO;
    if (strcmp(instruccion, "INIT_PROC") == 0) return INIT_PROC;
    if (strcmp(instruccion, "DUMP_MEMORY") == 0) return DUMP_MEMORY;
    if (strcmp(instruccion, "EXIT") == 0) return EXIT;

    log_error(cpu_log, "Instrucción desconocida: %s", instruccion);
    return -1; // Instrucción no válida
}

void serializar_pedido_instruccion(t_buffer* buffer) {
    agregar_uint32_a_buffer(buffer, pid);
    agregar_uint32_a_buffer(buffer, pc);
}

void recibir_instruccion(char** instruccion) {
    if(recibir_cop(socket_memoria) != RETORNAR_INSTRUCCION){
        log_error(cpu_log, "Erroneo envio de instruccion de memoria, COP != RETORNAR_INSTRUCCION");
        return;
    }
    t_buffer* buffer_respuesta = NULL;
    if(!recibir_buffer(socket_memoria, &buffer_respuesta)){
        log_error(cpu_log, "Fallo al recibir la instrucción del proceso");
        return;
    }
    leer_string(buffer_respuesta, instruccion);
    destruir_buffer(buffer_respuesta);
}

// *-*-*-*-*-*-*INSTRUCCIONES*-*-*-*-*-*-*//

void go_to(int valor){
    pc = valor;
}
void write_mem(int direccionLogica, char* contenido){
    if(CPU_CFG->ENTRADAS_CACHE > 0){ //Si hay cache, se hace todo el proeceso mediante cache
        escribir_cache(direccionLogica, contenido, strlen(contenido), socket_memoria, pid);
        return;
    }

    uint32_t direccionFisica = get_direccion_fisica(direccionLogica, pid, socket_memoria);
    t_buffer* buffer = crear_buffer((sizeof(uint32_t)*2) + sizeofStringAEnviar(contenido));
    agregar_uint32_a_buffer(buffer, pid);
    agregar_uint32_a_buffer(buffer, direccionFisica);
    agregar_string_a_buffer(buffer, contenido);
    crear_paquete_y_enviar(buffer, socket_memoria, WRITE_MEM);
    destruir_buffer(buffer);
    if(recibir_cop(socket_memoria) != OK){
        log_error(cpu_log, "Error al escribir en memoria");
        return;
    }
    log_info(cpu_log, "PID: %d, Accion : ESCRIBIR, Direccion Fisica: %d, Valor: %s", pid, direccionFisica, contenido);
}

void read_mem(int direccionLogica, int tamanio){  //Supongo que la direccion es un int, ni idea
    
    if(CPU_CFG->ENTRADAS_CACHE > 0){ //Si hay cache, se hace todo el proeceso mediante cache
        char* contenido = leer_cache(direccionLogica, tamanio, socket_memoria, pid);
        log_debug(cpu_log, "Contenido leido de memoria: %s", contenido);
        free(contenido); // Libera la memoria del contenido recibido  
        return;
    }

    uint32_t direccionFisica = get_direccion_fisica(direccionLogica, pid, socket_memoria);
    t_buffer* buffer = crear_buffer(sizeof(uint32_t)*3);
    agregar_uint32_a_buffer(buffer, pid);
    agregar_uint32_a_buffer(buffer, direccionFisica);
    agregar_uint32_a_buffer(buffer, tamanio);
    crear_paquete_y_enviar(buffer, socket_memoria, READ_MEM);
    destruir_buffer(buffer);
    if(recibir_cop(socket_memoria) != OK){
        log_error(cpu_log, "Error al leer en memoria con socket %d, DL: %d, DF: %d, tamanio: %d", socket_memoria, direccionLogica, direccionFisica, tamanio);
        return;
    }

    char* contenido = NULL;
    if(!recibir_string(socket_memoria, &contenido)){
        log_error(cpu_log, "Error al recibir el contenido de memoria con socket %d, DL: %d, DF: %d, tamanio: %d", socket_memoria, direccionLogica, direccionFisica, tamanio);
        return;
    } // Recibe el contenido leido de memoria

    log_info(cpu_log, "PID: %d, Accion : LECTURA, Direccion Fisica: %d, Valor: %s", pid, direccionFisica, contenido);
    free(contenido); // Libera la memoria del contenido recibido   
}

 // SYSCALLS
void io(char* dispositivo, uint32_t tiempo){
    t_buffer* buffer = crear_buffer(sizeof(uint32_t) + sizeofStringAEnviar(dispositivo));
    agregar_string_a_buffer(buffer, dispositivo);
    agregar_uint32_a_buffer(buffer, tiempo);
    crear_paquete_y_enviar(buffer, socket_dispatch, ESPERA_IO );
    destruir_buffer(buffer);
}

void init_proc(char* path_archivo, uint32_t tamanio){
    t_buffer* buffer = crear_buffer(sizeof(uint32_t) + sizeofStringAEnviar(path_archivo));
    agregar_string_a_buffer(buffer, path_archivo);
    agregar_uint32_a_buffer(buffer, tamanio);
    crear_paquete_y_enviar(buffer, socket_dispatch, INICIAR_PROC);
    destruir_buffer(buffer);
    
    log_debug(cpu_log, "Solicitud de INIT_PROC enviada a Kernel, esperando respuesta...");
    op_code respuesta = recibir_cop(socket_dispatch);
    if(respuesta != OK){
        log_error(cpu_log, "Error al iniciar proceso en kernel, respuesta: %d", respuesta);
        return;
    }
}
void dump_memory(){
    enviar_numero(socket_dispatch, pid, DUMP_MEM);
}
void exit_proc(){
    enviar_numero(socket_dispatch, pid, EXIT_PROC);
}
