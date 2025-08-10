#include "../include/planificador_medio_plazo.h"


void agregar_proceso_a_bloqueado(t_PCB* proceso) {
    t_proceso_bloqueado* procesoBloq = malloc(sizeof(t_proceso_bloqueado));
    procesoBloq->proceso = proceso;
    pthread_create(&(procesoBloq->hilo_contador), NULL, (void*)contador_bloqueado, (void*)procesoBloq);
    
    pthread_mutex_lock(&mtxAccesoBlock); //Inicio Mutex
        list_add(cola_blocked, procesoBloq);
    pthread_mutex_unlock(&mtxAccesoBlock); //Fin Mutex
    
    bloquear_proceso(proceso);
}


//Busca un proceso en la cola BLOCKED y lo quita, si no lo encuentra busca en SUSP_BLOCKED
//Si lo encuentra, lo agrega a la cola READY o SUSP_READY dependiendo de su estado
//Retorna 1 si lo encontró en BLOCKED, 0 si lo encontró en SUSP_BLOCKED y -1 si no lo encontró en ninguna de las dos colas (hubo un error)
int quitar_proceso_de_bloqueado(t_PCB* proceso) {
    desbloquear_proceso(proceso); //Desbloquea el proceso
    t_proceso_bloqueado* procBloqueado = mtx_quitar_de_cola_blocked(proceso->pid);
    if (procBloqueado != NULL) {
        int errnopthread_cancel = pthread_cancel(procBloqueado->hilo_contador);
        if(errnopthread_cancel != 0){
            log_error(main_log, "Error al cancelar el hilo contador del proceso PID: %d, con error numero: %d", proceso->pid, errnopthread_cancel);
        }
        log_trace(main_log, "Hilo contador del proceso PID: %d cancelado, haciendo el join", proceso->pid);
        mtx_agregar_proceso_a_cola(cola_ready, proceso, &mtxAccesoReady, READY);
        log_info(main_log, "PID: %d pasó de BLOCKED a READY", proceso->pid);
        pthread_join(procBloqueado->hilo_contador, NULL); //Espera a que el hilo contador termine
        free(procBloqueado); //Libera la memoria del proceso bloqueado
        post_smf_binario(&smfPlanifCorto);
        return 1; //Proceso encontrado en blocked y quitado
    }

    if(mtx_remover_proceso_de_cola_sin_indice(cola_susp_blocked, proceso, &mtxAccesoSuspBlock)) { 
        mtx_agregar_proceso_a_cola(cola_susp_ready, proceso, &mtxAccesoSuspReady, SUSP_READY);
        log_info(main_log, "PID: %d pasó de SUSP_BLOCKED a SUSP_READY", proceso->pid);
        sem_post(&smfPlanifLargo); //Libera el semaforo de planificacion larga
        post_smf_binario(&smfMemFull);
        return 0; //Proceso encontrado en susp_blocked
    }
    
    log_error(main_log, "PID: %d no encontrado en BLOCKED ni en SUSP_BLOCKED", proceso->pid);
    return -1; //Proceso no encontrado en ninguna de las colas
}

void contador_bloqueado(void* arg) {
    t_proceso_bloqueado* proceso_bloq = (t_proceso_bloqueado*) arg;
    log_trace(main_log, "Contador de bloqueado iniciado para PID: %d, esperando %d milisegundos", proceso_bloq->proceso->pid, KERNEL_CFG->TIEMPO_SUSPENSION);
    usleep(KERNEL_CFG->TIEMPO_SUSPENSION*1000);

    pthread_mutex_lock(&mtxAccesoBlock); //Inicio Mutex
    if(list_remove_element(cola_blocked, proceso_bloq)) {
        pthread_mutex_unlock(&mtxAccesoBlock); //Fin Mutex
        guardar_mt_en_estado_actual(proceso_bloq->proceso);

        pthread_mutex_lock(&mtxAccesoSuspBlock); //Inicio Mutex
            pedir_swap_out(proceso_bloq->proceso->pid);
            agregar_proceso_a_cola(cola_susp_blocked, proceso_bloq->proceso, SUSP_BLOCKED);
        pthread_mutex_unlock(&mtxAccesoSuspBlock); //Fin Mutex
        
        post_smf_binario(&smfMemFull);
        log_info(main_log, "PID: %d pasó de BLOCKED a SUSP_BLOCKED", proceso_bloq->proceso->pid);
        free(proceso_bloq);
        return;
    }
    pthread_mutex_unlock(&mtxAccesoBlock); //fin Mutex

    log_warning(main_log, "Contador de bloqueado finalizado para PID: %d pero no proceso no estaba en la cola de bloqueados", proceso_bloq->proceso->pid);
}

void pedir_swap_out(uint32_t pid) {
    
    log_debug(main_log, "Pidiendo SWAP OUT para PID: %d", pid);
    int socketMemoria = crear_conexion(main_log, "MEMORIA", KERNEL_CFG->IP_MEMORIA, KERNEL_CFG->PUERTO_MEMORIA);
    if (socketMemoria == -1) {
        log_error(main_log, "No se pudo conectar a la memoria");
        return;
    }
    enviar_numero(socketMemoria, pid, SUSP_PROC);
    op_code cop = recibir_cop(socketMemoria);
    if(cop != OK){
        log_error(main_log, "Error al pedir SWAP OUT (SUSP_PROC) para PID: %d, se recibio de respuesta: %d", pid, cop);
        close(socketMemoria);
        return;
    }
    else {
        log_debug(main_log, "SWAP OUT (SUSP_PROC) para PID: %d solicitado correctamente", pid);
        close(socketMemoria);
        return;
    }
    
}

t_proceso_bloqueado* mtx_quitar_de_cola_blocked(int pid){
    bool _procesoBloq_x_pid(void* procBloq) {
        return ((t_proceso_bloqueado*)procBloq)->proceso->pid == pid;
    }
    pthread_mutex_lock(&mtxAccesoBlock); //Inicio Mutex
        t_proceso_bloqueado* procesoBloq = list_find(cola_blocked, _procesoBloq_x_pid);
        if(procesoBloq) {
            if(list_remove_element(cola_blocked, procesoBloq)) {
                log_debug(main_log, "PID: %d removido de la cola BLOCKED", procesoBloq->proceso->pid);
            }
            else{
                log_error(main_log, "Error al remover PID: %d de la cola BLOCKED, pid recibido en funcion: %d", procesoBloq->proceso->pid, pid);
                procesoBloq = NULL; //Si no lo pudo quitar, retorno NULL
            }
        }
    pthread_mutex_unlock(&mtxAccesoBlock); //Fin Mutex
    return procesoBloq;
}