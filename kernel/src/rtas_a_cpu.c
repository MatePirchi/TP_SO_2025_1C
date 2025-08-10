#include "../include/rtas_a_cpu.h"
t_list* listaCPUdisp = NULL;


//Termina de atender a la cpu que se conecto por Dispatch
//Recibe el ID de la CPU, espera a que se conecte al server de interrupcion, le asigna un socket de interrupcion 
//y lo agrega a la lista de CPUs disponibles
void* guardar_nueva_cpu(void* args){
    t_guardar_cpu_args* guardar_args = (t_guardar_cpu_args*) args;
    int socketDispatch = guardar_args->socketDispatch;
    int socketEscuchaInterrupt = guardar_args->socketEscuchaInterrupt;
    free(guardar_args); //Libera la memoria de los argumentos

    if(listaCPUdisp == NULL){ //Si la lista de CPUs disponibles no esta inicializada, la inicializa
        listaCPUdisp = list_create();
    }
    int idCPU = recibir_numero(socketDispatch);

    pthread_mutex_lock(&mtxEscuchaIntrrpt); //Inicio mutex se espera la conexion de CPU a el server de Interrupt
    send_codigo_op(socketDispatch, OK);
    
    int fdInterrpt = esperar_cliente(main_log, "INTERRUPT", socketEscuchaInterrupt); //Esperamos a que la CPU se conecte al server de interrupcion

    pthread_mutex_unlock(&mtxEscuchaIntrrpt); //Fin mutex
    
    if (recibir_cop(fdInterrpt) != NUEVA_CPU){ //Recibimos el codigo de operacion de la CPU
        log_error(main_log, "Se esperaba el codigo de operacion NUEVA_CPU, pero se recibio otro codigo");
        exit(EXIT_FAILURE);
    }
    
    if(recibir_numero(fdInterrpt) != idCPU){//Recibimos el ID de la CPU desde el socket de interrupcion
        log_error(main_log, "Se esperaba el ID de la CPU %d, pero se recibio otro ID", idCPU);
        exit(EXIT_FAILURE);
    } 

    agregar_cpu_disp(socketDispatch, fdInterrpt, idCPU);
    log_debug(main_log, "Se ha agregado una nueva CPU con ID: %d", idCPU);
    send_codigo_op(socketDispatch, OK);
    return NULL;
}


void hacer_pedido_IO(int socketCPU, t_PCB* proceso, t_buffer* buffer) {
    char* nombreIO;
    uint32_t tiempoSleep;
    leer_string(buffer, &nombreIO);
    leer_uint32(buffer, &tiempoSleep);
    destruir_buffer(buffer);
    t_io* ioBuscado = buscar_tipo_IO(nombreIO);
    if(ioBuscado == NULL){ //Si no existe el IO, no se puede enviar la solicitud
        log_error(main_log, "Fallo al enviar solicitud a IO '%s' para el proceso %d. Lo pasamos a EXIT.", nombreIO, proceso->pid);
        mandar_proceso_bloqueado_a_exit(proceso); //Manda el proceso a EXIT
        free(nombreIO);
        return;
    }
    log_info(main_log, "## %d - Bloqueado por IO: %s", proceso->pid, nombreIO);
    io_agregar_proceso_a_bloqueado(proceso, ioBuscado); //Agrega el proceso a la lista de bloqueados del IO
    

    bool exito = enviar_solicitud_a_IO_disponible(ioBuscado, tiempoSleep, proceso->pid);
    if(!exito){
        log_error(main_log, "Fallo al enviar solicitud a IO '%s' para el proceso %d. Lo pasamos a EXIT.", nombreIO, proceso->pid);
        pasar_de_bloqIO_a_exit(proceso, ioBuscado);
        free(nombreIO);
        return;
    }
    free(nombreIO); //Libera la memoria del nombre del IO
    io_quitar_proceso_de_bloqueado(proceso, ioBuscado); //Quita el proceso de la lista de bloqueados del IO
    log_info(main_log, "## %d - Finalizó IO y pasa a READY/SUSP_READY", proceso->pid);
    quitar_proceso_de_bloqueado(proceso); //Quita el proceso de la cola de bloqueados
}

void iniciar_proceso_por_cpu(int socketCPU){
    t_buffer* buffer = NULL;
    if (!recibir_buffer(socketCPU, &buffer)){
        log_error(main_log, "No se pudo recibir el buffer del CPU");
        return;
    }
    char* pathArchivo;
    leer_string(buffer, &pathArchivo);
    uint32_t tamanio;
    leer_uint32(buffer, &tamanio);
    destruir_buffer(buffer);
    t_PCB* nuevoProc = crear_proceso(pathArchivo, tamanio); 
    mtx_agregar_proceso_a_cola(cola_new, nuevoProc, &mtxAccesoNew, NEW);
    log_debug(main_log, "Nuevo proceso creado: PID %d, Path: %s, Tamanio: %d", nuevoProc->pid, pathArchivo, tamanio);
    sem_post(&smfPlanifLargo); //Indica que hay un proceso en NEW y que el planificador largo puede empezar a planificar
    send_codigo_op(socketCPU, OK);
    free(pathArchivo); //Libera la memoria del path del archivo
}

void enviar_pedido_DUMP_a_memoria(t_PCB* pcb) {
    // Crear y enviar solicitud a memoria
    int socketMemoria = crear_conexion(main_log, "MEMORIA", KERNEL_CFG->IP_MEMORIA, KERNEL_CFG->PUERTO_MEMORIA);
    if (socketMemoria == -1) {
        log_error(main_log, "No se pudo conectar a la memoria");
        return;
    }
    enviar_numero(socketMemoria, pcb->pid, DUMP_MEM); // Enviar PID del proceso
    log_debug(main_log, "Solicitud DUMP_MEMORY enviada a memoria para PID %d", pcb->pid);
    
    if(recibir_cop(socketMemoria) != OK){
        log_error(main_log, "Error al recibir respuesta de memoria para DUMP_MEMORY del PID %d", pcb->pid);
        pasar_de_exec_exit(pcb); //Si hubo error, pasamos el proceso a EXIT
        return;
    }
    quitar_proceso_de_bloqueado(pcb); //Quita el proceso de la cola de bloqueados por DUMP_MEMORY
}

void pasar_de_exec_exit(t_PCB* proceso) {
    agregar_proceso_a_cola(cola_exit, proceso, EXIT);
    sem_post(&smfExit);
    log_info(main_log, "PID: %d pasó de EXEC a EXIT", proceso->pid);
}

void pasar_de_bloqIO_a_exit(t_PCB* proc, t_io* ioBloq){
    io_quitar_proceso_de_bloqueado(proc, ioBloq); //Quita el proceso de la lista de bloqueados del IO
    mandar_proceso_bloqueado_a_exit(proc); //Manda el proceso a EXIT
}

void mandar_proceso_bloqueado_a_exit(t_PCB* proceso) {
    if (proceso == NULL) {
        log_error(main_log, "No se pudo enviar el proceso a EXIT porque es NULL");
        return;
    }
    desbloquear_proceso(proceso); //Desbloquea el proceso
    agregar_proceso_a_cola(cola_exit, proceso, EXIT); //Agrega el proceso
    sem_post(&smfExit);
    log_info(main_log, "PID: %d pasó de BLOCKED a EXIT", proceso->pid);
}


void agregar_cpu_disp(int socket_dispatch, int socket_interrupt, int idCPU) {
    if (listaCPUdisp == NULL) { 
        listaCPUdisp = list_create();
    }
    t_CPUdisp* cpu_libre = malloc(sizeof(t_CPUdisp));
    cpu_libre->socket_dispatch =  socket_dispatch;
    cpu_libre->socket_interrupt = socket_interrupt;
    cpu_libre->idCPU = idCPU;
    cpu_libre->libre = true;
    sem_init(&cpu_libre->smfEnvioInterrupt, 0, 1); //Inicializa el semaforo de envio de interrupciones a 1
    sem_post(&smfCPUsLibres);

    pthread_mutex_lock(&mtxAccesoCPUdisp); //Inicio Mutex 
        list_add(listaCPUdisp, cpu_libre);
    pthread_mutex_unlock(&mtxAccesoCPUdisp); //Fin Mutex

    listar_cpus(); //Lista las CPUs disponibles
    
}
//Lista todas las cpus en la lista de CPUs disponibles
void listar_cpus(){
    void _mostrar_cpu(void* ptr) { //closure definido para list_iterate
        t_CPUdisp* cpu = (t_CPUdisp*) ptr;
        log_trace(main_log, "---CPU ID: %d, Dispatch Socket: %d, Interrupt Socket: %d, Libre: %s", 
                 cpu->idCPU, cpu->socket_dispatch, cpu->socket_interrupt, cpu->libre ? "Sí" : "No");
    }
    pthread_mutex_lock(&mtxAccesoCPUdisp); //Inicio Mutex 
        list_iterate(listaCPUdisp, _mostrar_cpu); //Itera sobre la lista de CPUs disponibles y muestra sus datos
    pthread_mutex_unlock(&mtxAccesoCPUdisp); //Fin Mutex
}

t_proceso_ejecucion* buscar_proceso_por_socket(int socketCPU) {
    for (int i = 0; i < mtx_list_size(cola_ejec, &mtxAccesoEjec); i++) {
        t_proceso_ejecucion* entry = mtx_list_get(cola_ejec, i, &mtxAccesoEjec);
        if (entry->idCpu == socketCPU) {
            return entry;
        }
    }
    return NULL; // No encontrado
}

//Busca una CPU libre, lo marca como ocupado, y lo retorna. No disminuye el semaforo de CPUs libres.
//Retorna NULL si no hay CPUs libres.
t_CPUdisp* buscar_CPU_libre() {
    bool _es_cpu_libre(void* ptr) { //closure definido para filter de la lista de CPUs disponibles
        t_CPUdisp* cpu = (t_CPUdisp*) ptr;
        return cpu->libre; //Retorna true si la CPU esta libre
    };
    pthread_mutex_lock(&mtxAccesoCPUdisp); //Inicio Mutex
        t_CPUdisp * cpu_libre = list_find(listaCPUdisp, _es_cpu_libre); //Busca la primera CPU libre en la lista de CPUs disponibles
    pthread_mutex_unlock(&mtxAccesoCPUdisp); //Fin Mutex

    if(cpu_libre == NULL){//SI no hay CPUs libre retorna NULL
        return NULL; //retorna NULL si no hay CPUs libres
    }
    cpu_libre->libre = false; //Marca la CPU como ocupada
    return cpu_libre; //Retorna la CPU libre
}

t_PCB* buscar_y_quitar_PCB_de_ejec(int pid){
    t_proceso_ejecucion* procEjec = quitar_proc_ejecucion(pid);
    t_CPUdisp* cpu = encontrar_cpu_por_ID(procEjec->idCpu); //Busca la CPU que estaba ejecutando el proceso
    
    if (cpu == NULL || procEjec == NULL) {
        log_error(main_log, "No se encontró la CPU con ID %d o no se encontro el proceso en ejecucion de PID %d", procEjec->idCpu, pid);
        return NULL; //Si no se encuentra la CPU, retorna NULL
    }

    cpu->libre = true; //Marca la CPU como libre
    
    t_PCB* procesoBuscado = procEjec->proceso; //Obtengo el PCB del proceso buscado
    guardar_mt_en_estado_actual(procesoBuscado);
    log_debug(main_log, "## %d - removido de la cola de ejecucion", procesoBuscado->pid);
    free(procEjec); //Libero la estructura de ejecucion

    if(procesoBuscado->tiempo_inicio_rafaga != NULL){
        log_debug(main_log, "%d - guardando tiempo de inicio de rafaga", procesoBuscado->pid);
        guardar_tiempo_inicio_rafaga(procesoBuscado); //Guarda el tiempo de inicio de la rafaga
        if(procesoBuscado->desalojado_x_sjf){
            procesoBuscado->estimacion_rafaga = get_estimado_restante(procesoBuscado); //Actualiza la estimacion de rafaga del proceso
        }
        calcular_estimacion_rafaga(procesoBuscado); //Calcula la estimacion de rafaga del proceso
    }

    sem_post(&smfCPUsLibres); //Libera el semaforo de CPUs libres
    if(esperando_CPU_o_proc){
        post_smf_binario(&smfPlanifCorto); //Si estaba esperando una CPU o un proceso, libera el semaforo de planificacion corta
    }
    return procesoBuscado;
}

t_CPUdisp* encontrar_cpu_por_ID(int idCPU) {
    bool _es_cpu_id(void* ptr) { //closure definido para filter de la lista de CPUs disponibles
        t_CPUdisp* cpu = (t_CPUdisp*) ptr;
        return cpu->idCPU == idCPU; //Retorna true si la CPU es la buscada
    };

    pthread_mutex_lock(&mtxAccesoCPUdisp); //Inicio Mutex
        t_CPUdisp* cpu = list_find(listaCPUdisp, _es_cpu_id); //Busca la CPU por su ID en la lista de CPUs disponibles
    pthread_mutex_unlock(&mtxAccesoCPUdisp); //Fin Mutex

    if (cpu != NULL) {
        return cpu; //Retorna la CPU encontrada
    } else {
        log_error(main_log, "No se encontró la CPU con ID %d", idCPU);
        return NULL; //Si no se encuentra la CPU, retorna NULL
    }
}
