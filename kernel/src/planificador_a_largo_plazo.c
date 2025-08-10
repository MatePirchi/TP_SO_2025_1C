#include "../include/planificador_a_largo_plazo.h"

void inicializar_planificacion(char* pathPseudPrim, int tamanioPrim)  {
    t_PCB* primerProceso = crear_proceso(pathPseudPrim, tamanioPrim);
    agregar_proceso_a_new(primerProceso);
}

void iniciar_hilo_planificador_largo(pthread_t* hilo_planificador_largo, pthread_t* hilo_finalizador_procs) {
    if (pthread_create(hilo_planificador_largo, NULL, planificador_a_largo_plazo, NULL) != 0){
        log_error(main_log, "ERROR AL CREAR EL HILO PLANIFICADOR A LARGO PLAZO");
        exit(EXIT_FAILURE);
    }
    //pthread_detach(*hilo_planificador_largo); Uso este hilo para que no se finalice el main
    if (pthread_create(hilo_finalizador_procs, NULL, (void*) finalizador_de_procs, NULL) != 0){
        log_error(main_log, "ERROR AL CREAR EL HILO FINALIZADOR DE PROCS");
        exit(EXIT_FAILURE);
    }
}


void* planificador_a_largo_plazo(void* args) {
    bool ordenarPorSJF = strcmp(KERNEL_CFG->ALGORITMO_INGRESO_A_READY, "FIFO") != 0;

    while (1) {
        sem_wait(&smfPlanifLargo); //Semaforo de coordinacion. Solo va a planificar si hay un proceso en NEW o en SUSP_READY
        if(!mtx_list_is_empty(cola_susp_ready, &mtxAccesoSuspReady)) {
            log_trace(main_log, "Hay procesos en SUSP_READY, intentando pasarlos a READY");
            reordenar_cola_susp_ready(ordenarPorSJF);
            intentar_pasar_primer_proc_de_suspReady_a_ready();
        }
        else{    
            log_trace(main_log, "Hay procesos en NEW, intentando pasarlos a READY");
            reordenar_cola_new(ordenarPorSJF);
            intentar_pasar_primer_proc_de_new_a_ready();
        }
    }
}
//Intenta pasar el primer proceso de la cola a ready
//Toma el primer proceso de la cola y hace el pedido a memoria
//Si hay espacio en memoria, lo pasa a ready. Si no, lo deja en la cola y espera a que se libere memoria (no vuelve a intentar cargarlo a ready)
void intentar_pasar_primer_proc_de_suspReady_a_ready(){
    t_PCB* primero = mtx_list_get(cola_susp_ready, PRIMERA_POS, &mtxAccesoSuspReady);
    if (pedir_swap_in(primero->pid)) {

        mtx_remover_proceso_de_cola(cola_susp_ready, PRIMERA_POS, &mtxAccesoSuspReady); //Quita el proceso de la cola SUSP_READY
        mtx_agregar_proceso_a_cola(cola_ready, primero, &mtxAccesoReady, READY); //Agrega el proceso a la cola READY
        log_info(main_log, "PID: %d pasó de SUSP_READY a READY", primero->pid);
        
        post_smf_binario(&smfPlanifCorto);
        return;
    } else {
        log_debug(main_log, "Memoria llena. Proceso %d sigue en SUSP_READY", primero->pid);
        sem_post(&smfPlanifLargo); //No se pudo pasar a proc a ready, queda en la cola previa
        sem_wait(&smfMemFull); //El semaforo de memoria se pone en 0, indicando que el planificador largo esta esperando a que haya memoria disponible
        sem_wait(&smfMemFull); //El planificador espera a que haya memoria disponible
        sem_post(&smfMemFull); //El semaforo de memoria se pone en 1, indicando que el planificador largo ya no esta esperando a que haya memoria disponible
        // Lo hice asi para no chequear disponibilidad de memoria cada x tiempo, no se si se les ocurre algo mejor
        // Se puede hacer con un bool que indique si esta esperando o no, pero no se si es mejor por el tema de variables compartidas y eso
        return;
    }
}
void intentar_pasar_primer_proc_de_new_a_ready(){
    t_PCB* primero = mtx_list_get(cola_new, PRIMERA_POS, &mtxAccesoNew);
    if (pedido_memoria(primero)) {
        mtx_remover_proceso_de_cola(cola_new, PRIMERA_POS, &mtxAccesoNew); //Quita el proceso de la cola NEW
        mtx_agregar_proceso_a_cola(cola_ready, primero, &mtxAccesoReady, READY); //Agrega el proceso a la cola READY
        log_info(main_log, "PID: %d pasó de NEW a READY", primero->pid);

        post_smf_binario(&smfPlanifCorto);
        return;
    } else {
        log_debug(main_log, "Memoria llena. Proceso %d sigue en NEW", primero->pid);
        sem_post(&smfPlanifLargo); //No se pudo pasar a proc a ready, queda en la cola previa
        sem_wait(&smfMemFull); //Semaforo binario, esta esperando a que haya memoria disponible
        return;
    }
}

void reordenar_cola_new(bool ordenarPorSJF) {
    
    if(ordenarPorSJF){
        pthread_mutex_lock(&mtxAccesoNew);
            manejar_proceso_mas_chico(cola_new);
        pthread_mutex_unlock(&mtxAccesoNew);
    } else{
        //por defecto la cola esta ordenada por FIFO, ya que ni bien entra se agrega al final de la cola. Asi que no se deberia hacer nada
    }
}
void reordenar_cola_susp_ready(bool ordenarPorSJF) {
    if(ordenarPorSJF){
        pthread_mutex_lock(&mtxAccesoSuspReady);
            manejar_proceso_mas_chico(cola_susp_ready);
        pthread_mutex_unlock(&mtxAccesoSuspReady);
    } else{
        //por defecto la cola esta ordenada por FIFO, ya que ni bien entra se agrega al final de la cola. Asi que no se deberia hacer nada
    }
}

void manejar_proceso_mas_chico(t_list* cola) {
    bool _comparar_tamanios(void* a, void* b){
        t_PCB* pcb1 = (t_PCB*)a;
        t_PCB* pcb2 = (t_PCB*)b;
        return pcb1->tamanio < pcb2->tamanio;
    }
    list_sort(cola, _comparar_tamanios);
}

bool pedir_swap_in(uint32_t pid) {
    
    log_debug(main_log, "Pidiendo SWAP IN para PID: %d", pid);
    int socketMemoria = crear_conexion(main_log, "MEMORIA", KERNEL_CFG->IP_MEMORIA, KERNEL_CFG->PUERTO_MEMORIA);
    if (socketMemoria == -1) {
        log_error(main_log, "No se pudo conectar a la memoria");
        return false;
    }
    enviar_numero(socketMemoria, pid, DESUSP_PROC);
    op_code cod = recibir_cop(socketMemoria);
    switch (cod){
    case OK:
        log_debug(main_log, "SWAP IN (DESUSP_PROC) para PID: %d solicitado correctamente", pid);
        return true;
        break;
    case NO_MEMORY:
        log_debug(main_log, "No hay memoria");
        break;
    default:
        log_error(main_log, "Error al pedir SWAP IN (DESUSP_PROC) para PID: %d, se recibio de respuesta: %d", pid, cod);
        break;
    }
    return false;
}

bool pedido_memoria(t_PCB* proc_a_enviar) {
    // Enviar solicitud de memoria al socket del kernel
    int socketMemoria = crear_conexion(main_log, "MEMORIA", KERNEL_CFG->IP_MEMORIA, KERNEL_CFG->PUERTO_MEMORIA);
    if (socketMemoria == -1) {
        log_error(main_log, "No se pudo conectar a la memoria");
        return false;
    }
    t_nuevo_proceso* nuevo_proceso = malloc(sizeof(t_nuevo_proceso));
    nuevo_proceso->pid = proc_a_enviar->pid;
    nuevo_proceso->tamanio = proc_a_enviar->tamanio;
    nuevo_proceso->path_pseudocodigo = string_duplicate(proc_a_enviar->path_pseudocodigo);
    enviar_nuevo_proc(nuevo_proceso, socketMemoria);
    
    free(nuevo_proceso->path_pseudocodigo);
    free(nuevo_proceso);
    // Recibir respuesta de la memoria
    op_code cod = recibir_cop(socketMemoria);
    switch(cod){
        case OK:
            log_debug(main_log, "Se le asigno memoria al proceso %d", proc_a_enviar->pid);
            break;
        case NO_MEMORY:
            log_debug(main_log, "No hay memoria");
            return false;
        default:
            log_debug(main_log, "Error al recibir respuesta de memoria");
            return false;
    }
    

    return true;
}

bool enviar_nuevo_proc (t_nuevo_proceso* nuevo_proceso, int socket_cliente) {
    t_buffer* buffer = crear_buffer(sizeof(uint32_t) * 2 + sizeofStringAEnviar(nuevo_proceso->path_pseudocodigo));
    if (buffer == NULL) {
        return false;
    }
    // Serializar el PCB
    serializar_proceso_nuevo(buffer, nuevo_proceso);
    // Enviar el paquete al cliente
    crear_paquete_y_enviar(buffer, socket_cliente, GUARDAR_PROCESO);
    // Liberar memoria del buffer
    destruir_buffer(buffer);
    
    return true;
}

void serializar_proceso_nuevo(t_buffer* buffer, t_nuevo_proceso* nuevo_proceso) {
   agregar_uint32_a_buffer(buffer, nuevo_proceso->pid);
   agregar_uint32_a_buffer(buffer, nuevo_proceso->tamanio);
   agregar_string_a_buffer(buffer, nuevo_proceso->path_pseudocodigo);
}

void agregar_proceso_a_new(t_PCB* proceso) {
    mtx_agregar_proceso_a_cola(cola_new, proceso, &mtxAccesoNew, NEW);
    sem_post(&smfPlanifLargo); //Indica que hay un proceso en NEW y que el planificador largo puede empezar a planificar
}
void finalizador_de_procs(){
    while(1){
        sem_wait(&smfExit); //Espera a que haya un proceso en la cola de exit transitoria
        finalizar_proceso(list_remove(cola_exit, 0)); //Quita el primer proceso de la cola de exit transitoria y lo finaliza
    }
}

void finalizar_proceso(t_PCB* proceso) {    
    int socket_kernel = crear_conexion(main_log, "MEMORIA", KERNEL_CFG->IP_MEMORIA, KERNEL_CFG->PUERTO_MEMORIA);
    if (socket_kernel == -1) {
        log_error(main_log, "No se pudo conectar a la memoria");
        return;
    }
    enviar_numero(socket_kernel, proceso->pid, EXIT_PROC);
    if(recibir_cop(socket_kernel) != OK){
        log_error(main_log, "Error al finalizar proceso en memoria");
        return;
    }
    log_info(main_log, "## %d - Finaliza el proceso", proceso->pid);
    guardar_mt_en_estado_actual(proceso);
    log_info(main_log, "## %d - Metricas de Estado: NEW %d %lu, READY %d %lu, EXEC %d %lu, BLOCKED %d %lu, SUSP_READY %d %lu, SUSP_BLOCKED %d %lu, EXIT %d %lu", 
        proceso->pid, 
        proceso->me[NEW], proceso->mt[NEW],
        proceso->me[READY], proceso->mt[READY],
        proceso->me[EXEC], proceso->mt[EXEC],
        proceso->me[BLOCKED], proceso->mt[BLOCKED], 
        proceso->me[SUSP_READY], proceso->mt[SUSP_READY],
        proceso->me[SUSP_BLOCKED], proceso->mt[SUSP_BLOCKED],
        proceso->me[EXIT], proceso->mt[EXIT] );

    destruir_pcb(proceso);
    int valorSem;
    sem_getvalue(&smfMemFull, &valorSem); //Obtiene el valor del semaforo de memoria
    if( valorSem == 0){
        sem_post(&smfMemFull); //Si el planificador esta esperando para mas memoria, este le avisa que chequee por mas memoria disponible 
    } //Si no esta esperando entonces no hace nada
}