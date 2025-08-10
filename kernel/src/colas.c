#include "../include/colas.h"

t_list* cola_ejec;
t_list* cola_new;
t_list* cola_ready;
t_list* cola_susp_ready;
t_list* cola_exit;
t_list* cola_blocked;
t_list* cola_susp_blocked;


bool esperando_CPU_o_proc = false;


void inicializar_colas() {
    cola_new = list_create();
    cola_ready = list_create();
    cola_susp_ready = list_create();
    cola_ejec = list_create();
    cola_exit = list_create();
    cola_blocked = list_create();
    cola_susp_blocked = list_create();

    log_debug(main_log, "Colas inicializadas: NEW, READY, SUSP_READY, BLOCKED y EJEC");
    
}

void destruir_colas() {
    void _free_pcb(void* elem) {
        t_PCB* pcb = (t_PCB*) elem;
        destruir_pcb(pcb);
    }
    list_destroy_and_destroy_elements(cola_new, _free_pcb);
    list_destroy_and_destroy_elements(cola_ready, _free_pcb);
    list_destroy_and_destroy_elements(cola_susp_ready, _free_pcb);
    list_destroy_and_destroy_elements(cola_susp_blocked, _free_pcb);
    list_destroy_and_destroy_elements(cola_exit, _free_pcb);
    list_destroy(cola_blocked);
    list_destroy(cola_ejec);
    log_debug(main_log, "Colas destruidas");
}

//Quita un proceso en ejecucion con pid "pid" de la lista de procesos en ejecucion y lo retorna
//Utiliza un mutex (mtxAccesoEjec) para evitar condiciones de carrera al acceder a la lista de ejecucion
t_proceso_ejecucion* quitar_proc_ejecucion(int pid){
    bool _es_proceso(void* ptr){ //closure definido para filter de la lista de instancias de IO
        t_proceso_ejecucion* proc = (t_proceso_ejecucion*) ptr;
        return proc->proceso->pid == pid;
    }
    pthread_mutex_lock(&mtxAccesoEjec); //Inicio Mutex
        t_proceso_ejecucion* procEjec = list_find(cola_ejec, _es_proceso);
        if(!list_remove_element(cola_ejec,(void*)procEjec)){ //Quito el proceso de ejecucion de la lista de ejecucion
            procEjec = NULL; //Si no lo pudo quitar, retorno NULL
        }
    pthread_mutex_unlock(&mtxAccesoEjec); //Libero el mutex
    log_debug(main_log, "Proceso PID %d removido de la cola EJEC", procEjec->proceso->pid);



    return procEjec;
}
// Agrega un proceso a la lista de ejecucion, inicia el temporizador en caso de SJF/SRT
//Utiliza un mutex (mtxAccesoEjec) para evitar condiciones de carrera al acceder a la lista de ejecucion
void agregar_proceso_a_ejecucion(t_PCB* proceso, int idCPU) {
    if (cola_ejec == NULL) {
            cola_ejec = list_create();
    }
    t_proceso_ejecucion* proceso_ejec = malloc(sizeof(t_proceso_ejecucion));
    proceso_ejec->proceso = proceso;
    proceso_ejec->idCpu = idCPU;

    proceso->estado = EXEC;
    proceso->me[EXEC]++;

    pthread_mutex_lock(&mtxAccesoEjec); //Inicio Mutex
        list_add(cola_ejec, proceso_ejec);
    pthread_mutex_unlock(&mtxAccesoEjec); //Libero el mutex

    reiniciar_temporizador_estado(proceso);
    
}

void agregar_proceso_a_cola(t_list* cola, t_PCB* proceso, Estado estado) {
    proceso->estado = estado;
    proceso->me[estado]++;
    list_add(cola, proceso);
    reiniciar_temporizador_estado(proceso);
    log_debug(main_log, "Proceso PID %d agregado a la cola %d", proceso->pid, estado);
}

void remover_proceso_de_cola(t_list* cola, int indice) {
    t_PCB* proceso = list_remove(cola, indice);
    guardar_mt_en_estado_actual(proceso);
    log_debug(main_log, "Proceso PID %d removido de la cola", proceso->pid);
}

//Un list_get(cola, indice) pero con mutex
void* mtx_list_get(t_list* cola, int index, pthread_mutex_t* mtxAcceso) {
    pthread_mutex_lock(mtxAcceso); //Inicio Mutex
        void* elemento = list_get(cola, index);
    pthread_mutex_unlock(mtxAcceso); //Fin Mutex
    return elemento;
}

int mtx_list_add(t_list* cola, t_PCB* proceso, pthread_mutex_t* mtxAcceso) {
    int indice;
    pthread_mutex_lock(mtxAcceso); //Inicio Mutex
        indice = list_add(cola, proceso);
    pthread_mutex_unlock(mtxAcceso); //Fin Mutex
    return indice;
}

int mtx_list_size(t_list* cola, pthread_mutex_t* mtxAcceso) {
    int size;
    pthread_mutex_lock(mtxAcceso); //Inicio Mutex
        size = list_size(cola);
    pthread_mutex_unlock(mtxAcceso); //Fin Mutex
    return size;
}

bool mtx_list_is_empty(t_list* cola, pthread_mutex_t* mtxAcceso) {
    bool isEmpty;
    pthread_mutex_lock(mtxAcceso); //Inicio Mutex
        isEmpty = list_is_empty(cola);
    pthread_mutex_unlock(mtxAcceso); //Fin Mutex
    return isEmpty;
}
//Agregar proceso con mutex
void mtx_agregar_proceso_a_cola(t_list* cola, t_PCB* proceso, pthread_mutex_t* mtxAcceso, Estado estado) {
    proceso->estado = estado;
    proceso->me[estado]++;
    pthread_mutex_lock(mtxAcceso); //Inicio Mutex
        list_add(cola, proceso);
    pthread_mutex_unlock(mtxAcceso); //Fin Mutex
    reiniciar_temporizador_estado(proceso);
    log_trace(main_log, "Proceso PID %d agregado a la cola %d", proceso->pid, estado);
}

void mtx_remover_proceso_de_cola(t_list* cola, int indice, pthread_mutex_t* mtxAcceso) {
    t_PCB* proceso;
    pthread_mutex_lock(mtxAcceso); //Inicio Mutex
        proceso = list_remove(cola, indice);
    pthread_mutex_unlock(mtxAcceso); //Fin Mutex
    guardar_mt_en_estado_actual(proceso);
    log_trace(main_log, "Proceso PID %d removido de la cola con estado %d", proceso->pid, proceso->estado);
}

bool mtx_remover_proceso_de_cola_sin_indice(t_list* cola, t_PCB* proceso, pthread_mutex_t* mtxAcceso) {
    bool encontrado;
    pthread_mutex_lock(mtxAcceso); //Inicio Mutex
        encontrado = list_remove_element(cola, proceso);
    pthread_mutex_unlock(mtxAcceso); //Fin Mutex
    guardar_mt_en_estado_actual(proceso);
    log_trace(main_log, "Proceso PID %d removido de la cola con estado %d", proceso->pid, proceso->estado);
    return encontrado;
}
