#include "../include/utilsPCB.h"



static u_int32_t pid_global = 0;


//Crea pcb de un proceso nuevo
t_PCB* crear_proceso(char* archivo, uint32_t tamanio){
    t_PCB* nuevo = malloc(sizeof(t_PCB));
    pthread_mutex_lock(&mtxAccesoPID);
    nuevo->pid = pid_global;
    pid_global++;
    pthread_mutex_unlock(&mtxAccesoPID);
    nuevo->pc = 0;
    nuevo->path_pseudocodigo = string_duplicate(archivo);
    nuevo->tamanio = tamanio;
    nuevo->tiempo_inicio = temporal_create();
    nuevo->estimacion_rafaga = KERNEL_CFG->ESTIMACION_INICIAL;
    nuevo->tiempo_inicio_rafaga = NULL;
    nuevo->desalojado_x_sjf = false;
    if(strcmp("FIFO", KERNEL_CFG->ALGORITMO_CORTO_PLAZO) != 0){ //Si no es FIFO, se necesita el temporizador de ráfaga, entonces se crea
        nuevo->tiempo_inicio_rafaga = temporal_create();
    }

    for(int i = 0; i < ESTADOS_TOTAL; i++){
        nuevo->me[i] = 0;
        nuevo->mt[i] = 0;
    }
    log_info(main_log, "## %d Se crea el proceso - Estado: NEW", nuevo->pid);
    return nuevo;
}

//Calcula la estimación de ráfaga del PCB y reinicia el temporizador tiempo_inicio_rafaga.
//EL valor se guarda en "estimacion_rafaga" del PCB, se sobrescribe el valor anterior (que seria est_rafaga_anterior)
void calcular_estimacion_rafaga(t_PCB* pcb) {
    if (pcb->tiempo_inicio == NULL) {
        log_error(main_log, "No se puede calcular la estimación de ráfaga porque el temporizador no está iniciado para el PCB con PID %d", pcb->pid);
        return; // No se puede calcular si el temporizador no está iniciado
    }
    
    // Calcular la nueva estimación de ráfaga
    pcb->estimacion_rafaga = (KERNEL_CFG->ALFA * temporal_gettime(pcb->tiempo_inicio_rafaga)) + ((1 - KERNEL_CFG->ALFA) * pcb->estimacion_rafaga);
}

//Frena el temporizador de rafaga, el valor que quede en el temporizador es el tiempo que se ejecutó la ráfaga
void guardar_tiempo_inicio_rafaga(t_PCB* pcb) {
    if (pcb->tiempo_inicio_rafaga == NULL) {
        log_error(main_log, "No se puede guardar el tiempo de inicio de ráfaga porque el temporizador no está iniciado para el PCB con PID %d", pcb->pid);
        return; // No se puede guardar si el temporizador no está iniciado
    }
    // Guardar el tiempo actual en milisegundos
    temporal_stop(pcb->tiempo_inicio_rafaga);
    log_trace(main_log, "Tiempo de inicio de ráfaga para el PCB con PID %d: %lu ms", pcb->pid, temporal_gettime(pcb->tiempo_inicio_rafaga));
}

//Calcula la diferencia entre el tiempo de ejecucion actual y el tiempo estimado de ejecucion de la ráfaga
//No modifica nada, solo hace el calculo y lo retorna. (Valor puede ser negativo si esta ejecutando por mas de lo estimado)
int64_t get_estimado_restante(t_PCB* pcb) {
    if (pcb->tiempo_inicio_rafaga == NULL) {
        return 0; // No se puede calcular si el temporizador no está iniciado
    }
    
    // Calcular la diferencia entre el tiempo actual y el tiempo de inicio de la ráfaga
    uint64_t tiempo_actual = temporal_gettime(pcb->tiempo_inicio_rafaga);
    int64_t diferencia = tiempo_actual - pcb->estimacion_rafaga;
    if (diferencia < 0){
        diferencia *= -1;
    }
    
    return diferencia;
}
//reinicia el temporizador en milisegundos de PCB
//retorna false si el temporizador no estaba iniciado
bool reiniciar_temporizador_ejecucion(t_PCB* pcb){
    if(pcb->tiempo_inicio_rafaga == NULL){
        return false;
    }
    temporal_destroy(pcb->tiempo_inicio_rafaga);
    pcb->tiempo_inicio_rafaga = temporal_create();
    return true;
}

//reinicia el temporizador en milisegundos de PCB
//retorna false si el temporizador no estaba iniciado
bool reiniciar_temporizador_estado(t_PCB* pcb){
    if(pcb->tiempo_inicio == NULL){
        return false;
    }
    temporal_destroy(pcb->tiempo_inicio);
    pcb->tiempo_inicio = temporal_create();
    return true;
}

//guarda el tiempo en milisegundos del PCB en el estado actual
//retorna false si el temporizador no estaba iniciado
bool guardar_mt_en_estado_actual(t_PCB* pcb){
    if(pcb->tiempo_inicio == NULL){
        return false;
    }
    uint64_t tiempo = temporal_gettime(pcb->tiempo_inicio);
    log_trace(main_log, "Guardando tiempo de estado %d para PID %d: %lu ms", pcb->estado, pcb->pid, tiempo);
    pcb->mt[pcb->estado] += tiempo;
    temporal_stop(pcb->tiempo_inicio);
    return true;
}

void destruir_pcb(t_PCB* pcb){
    temporal_destroy(pcb->tiempo_inicio);
    if(pcb->tiempo_inicio_rafaga != NULL) {
        temporal_destroy(pcb->tiempo_inicio_rafaga);
    }
    free(pcb->path_pseudocodigo);
    free(pcb);
}

void desbloquear_proceso(t_PCB* proceso) {
    guardar_mt_en_estado_actual(proceso);
    log_debug(main_log, "Proceso PID %d desbloqueado", proceso->pid);
}

void bloquear_proceso(t_PCB* proceso) {
    log_debug(main_log, "Proceso PID %d bloqueado", proceso->pid);
    proceso->estado = BLOCKED; // Cambia el estado a BLOCKED
    proceso->me[BLOCKED]++; // Incrementa el contador de bloqueados
    reiniciar_temporizador_estado(proceso);
}