#include "../include/planificador_corto_plazo.h"

void iniciar_hilo_planificador_corto(pthread_t* hilo_planificador_corto){
    if (pthread_create(hilo_planificador_corto, NULL, (void*)planificador_corto_plazo, NULL) != 0){
        log_error(main_log, "ERROR AL CREAR EL HILO PLANIFICADOR CORTO PLAZO");
        exit(EXIT_FAILURE);
    }
}

void planificador_corto_plazo(){
    if(strcmp(KERNEL_CFG->ALGORITMO_CORTO_PLAZO, "FIFO") == 0){
        planif_sin_desalojo(false); //FIFO sin desalojo
    } else if (strcmp(KERNEL_CFG->ALGORITMO_CORTO_PLAZO, "SJF") == 0){ //SJF sin desalojo
        planif_sin_desalojo(true);
    } else if (strcmp(KERNEL_CFG->ALGORITMO_CORTO_PLAZO, "SRT") == 0){ //SJF con desalojo
        planif_con_desalojo();
    } else {
        log_error(main_log, "Algoritmo de corto plazo no reconocido: %s", KERNEL_CFG->ALGORITMO_CORTO_PLAZO);
        exit(EXIT_FAILURE);
    }
}


//FIFO y SJF sin desalojo
void planif_sin_desalojo(bool OrdenarPorSJF){
    while(1){
        sem_trywait(&smfPlanifCorto);//Baja el semaforo a 0
        if(mtx_list_is_empty(cola_ready, &mtxAccesoReady)){
            log_debug(main_log, "Planificador corto plazo esperando a que llegue un nuevo proceso");
            sem_wait(&smfPlanifCorto); // Si no hay procesos en READY, espera a que llegue un nuevo proceso
        }

        sem_wait(&smfCPUsLibres); // Espera a que se libere una CPU
        //En este caso si o si se debe esperar a que se libere una CPU, ya que no tiene desalojo      
        
        if(OrdenarPorSJF){
            sjf_sin_desalojo();
        } //Si no se ordena por SJF, se asume que es FIFO entonces no se reordena
        t_CPUdisp* cpu = buscar_CPU_libre();
        t_PCB* proceso = pasar_proceso_de_ready_a_ejecucion(PRIMERA_POS, cpu->idCPU);
        enviar_proceso_a_cpu(proceso, cpu->socket_dispatch);
        esperar_pedido_dispatch(cpu, proceso);
    }
}
void sjf_sin_desalojo() {
    pthread_mutex_lock(&mtxAccesoReady);
    bool _comparar_estimaciones(void* a, void* b){
        t_PCB* pcb1 = (t_PCB*)a;
        t_PCB* pcb2 = (t_PCB*)b;
        return pcb1->estimacion_rafaga < pcb2->estimacion_rafaga;
    }
    list_sort(cola_ready, _comparar_estimaciones);
    void _iterador(void* elem) {
        t_PCB* pcb = (t_PCB*)elem;
        log_trace(main_log, "-----PID: %d, Estimación de ráfaga: %lu", pcb->pid, pcb->estimacion_rafaga);
    }
    list_iterate(cola_ready, _iterador);
    pthread_mutex_unlock(&mtxAccesoReady);
}

//SJF sin desalojo (SRT)
void planif_con_desalojo(){
    while (1){
        sem_wait(&smfPlanifCorto); //Se debe actualizar por cada vez que un proceso entra a READY, valor max = 1
        esperando_CPU_o_proc = false; // Resetea el flag de espera al inicio de cada ciclo del planificador
        sjf_sin_desalojo();// Ordena la cola ready por estimación de ráfaga
        bool se_envio_proc_a_CPU = false;
        do{
            se_envio_proc_a_CPU = sjf_con_desalojo();
        }while (se_envio_proc_a_CPU && !mtx_list_is_empty(cola_ready, &mtxAccesoReady));
        //Se seguira intentando mandar a exec hasta que no haya CPUs libres y no se haya enviado un proceso a CPU (no hubo desalojo)
        
        if(!mtx_list_is_empty(cola_ready, &mtxAccesoReady)){ //Si no quedan procesos en READY, entonces se debe esperar a que llegue un nuevo proceso (para ver si desaloja a alguno) o se libere una CPU
            log_debug(main_log, "Planificador corto plazo esperando a que se libere una CPU o llegue un nuevo proceso");
            esperando_CPU_o_proc = true; // Indica que se esta esperando a una CPU o a un proceso nuevo
        } else {
            log_debug(main_log, "No hay procesos en READY para planificar");
        }
    /* Problema de espera, si ya se replanifico y no hay mas CPUs libres, se debe esperar a un proceso nuevo (para replanif y chequear desalojo) o a que se libere una CPU.
       Como le aviso al planificador que se debe replanificar cuando llegue un proceso nuevo o se libere una CPU sin estar preguntando constantemente?
       Un proceso no puede hacer wait en 2 semaforos al mismo tiempo, por lo que no se puede hacer wait en el semaforo de procesos nuevos (smfPlanifCorto) y en el de CPUs libres.
       Se puede usar un unico semaforo que se actualice cada vez que se libere una CPU o llegue un proc nuevo, pero hay riesgo de que se haga el calculo de reordenamiento innecesariamente.
       Yo hice un flag que indica si se esta esperando a una CPU o a un proceso nuevo, tal que si se libera una CPU se haga un signal al semaforo de procesos nuevos unicamente si flag == true. 
    */
    }
}

bool sjf_con_desalojo() {
    int valorSem;
    sem_getvalue(&smfPlanifCorto, &valorSem);
    if(valorSem != 0){
        // Ordena la cola ready por estimación de ráfaga si hubo algun proceso nuevo
        sjf_sin_desalojo();        
    }

    t_PCB* proceso_nuevo = mtx_list_get(cola_ready, PRIMERA_POS, &mtxAccesoReady);


    t_CPUdisp* cpu = buscar_CPU_libre();

    if (cpu != NULL) {
        // Hay una CPU libre: se usa como siempre
        sem_wait(&smfCPUsLibres); // Espera a que se libere una CPU
        pasar_proceso_de_ready_a_ejecucion(PRIMERA_POS, cpu->idCPU);
        enviar_proceso_a_cpu(proceso_nuevo, cpu->socket_dispatch);
        esperar_pedido_dispatch(cpu, proceso_nuevo);
        return true; // Se envio proc a CPU
    } else {
        // No hay CPUs libres: buscar el proceso en ejecución con mayor tiempo restante
        t_proceso_ejecucion* proceso_mas_largo = NULL;
        pthread_mutex_lock(&mtxAccesoEjec); // Inicio Mutex
        for (int i = 0; i < list_size(cola_ejec); i++) {
            t_proceso_ejecucion* proc_ejec = list_get(cola_ejec, i);
            if (proceso_mas_largo == NULL || get_estimado_restante(proc_ejec->proceso) > get_estimado_restante(proceso_mas_largo->proceso)) {
                proceso_mas_largo = proc_ejec;
            }
        }
        t_PCB* proceso_a_desalojar = proceso_mas_largo->proceso;
        pthread_mutex_unlock(&mtxAccesoEjec); // Fin Mutex
        
        
        // Si el proceso nuevo tiene menor ráfaga estimada, desaloja
        if (proceso_nuevo->estimacion_rafaga < get_estimado_restante(proceso_a_desalojar)) {
            proceso_a_desalojar->desalojado_x_sjf = true;
            // Enviar señal de interrupción al CPU que ejecuta al proceso con mayor ráfaga restante
            t_CPUdisp* cpu_dslj = buscar_cpu_por_id(proceso_mas_largo->idCpu);
            if (cpu_dslj == NULL) {
                log_error(main_log, "No se encontró la CPU con ID %d", proceso_mas_largo->idCpu);
                exit(EXIT_FAILURE); // Finaliza el programa si no se pudo enviar la interrupción
            }
            if(proceso_a_desalojar->estado != EXEC){
                log_trace(main_log, "El proceso PID %d no está en estado EXEC, ya fue desalojado", proceso_a_desalojar->pid);
            }
            else if (sem_trywait(&(cpu_dslj->smfEnvioInterrupt)) == 0) {
                enviar_interrupcion_a_cpu(cpu_dslj->socket_interrupt, proceso_a_desalojar->pid, "PLANIF");
                sem_wait(&(cpu_dslj->smfEnvioInterrupt)); // Espera a que la CPU procese la interrupción
                sem_post(&(cpu_dslj->smfEnvioInterrupt)); // Libera el semáforo para que la CPU pueda procesar otra interrupción
            }

            sem_wait(&smfCPUsLibres);
            log_debug(main_log, "Proceso PID %d en CPU %d desalojado, cargando proceso PID %d", proceso_a_desalojar->pid, cpu_dslj->idCPU, proceso_nuevo->pid);
            while (!cpu_dslj->libre){ //Si la CPU liberada no es la que se le envio la interrupcion, espera a que se libere
                log_trace(main_log, "Se libero otra cpu, Esperando a que se libere la CPU %d", cpu_dslj->idCPU);
                sem_post(&smfCPUsLibres);
                sem_wait(&smfCPUsLibres); 
            }
            cpu_dslj->libre = false; // Marca la CPU como ocupada

            pasar_proceso_de_ready_a_ejecucion(PRIMERA_POS, cpu_dslj->idCPU);
            enviar_proceso_a_cpu(proceso_nuevo, cpu_dslj->socket_dispatch);
            esperar_pedido_dispatch(cpu_dslj, proceso_nuevo);

            log_info(main_log, "## PID: %d - Desalojado por algoritmo SJF/SRT", proceso_a_desalojar->pid); //log obligatorio
            log_debug(main_log, "Desalojando proceso PID %d en CPU: %d por proceso PID %d con ráfaga menor",
                     proceso_a_desalojar->pid, cpu_dslj->idCPU, proceso_nuevo->pid);
            return true; // Se envio proc a CPU
        } else {
            log_debug(main_log, "No se desaloja ningún proceso. Proceso PID %d espera en cola.", proceso_nuevo->pid);
            return false; // No se envio proc a CPU  
        }
    }
}

t_CPUdisp* buscar_cpu_por_id(int idCpu) {
    bool _es_cpu_con_id(void* ptr) {
        t_CPUdisp* cpu = (t_CPUdisp*) ptr;
        return cpu->idCPU == idCpu; // Retorna true si la CPU tiene el ID buscado
    }
    pthread_mutex_lock(&mtxAccesoCPUdisp); // Inicio Mutex
    t_CPUdisp* cpu = list_find(listaCPUdisp, _es_cpu_con_id);
    pthread_mutex_unlock(&mtxAccesoCPUdisp); // Fin Mutex

    return cpu; // Retorna el socket de la CPU encontrada o -1 si no se encontró
}

void enviar_proceso_a_cpu(t_PCB* proceso, int socket_dispatch) {
    t_buffer* buffer = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(buffer, proceso->pid);
    agregar_uint32_a_buffer(buffer, proceso->pc);
    
    crear_paquete_y_enviar( buffer, socket_dispatch, EJECUTAR_PROCESO);
    destruir_buffer(buffer);

    if (!proceso->desalojado_x_sjf){
        reiniciar_temporizador_ejecucion(proceso); // Reinicia el temporizador de ejecución del PCB
    }
    else{
        temporal_resume(proceso->tiempo_inicio_rafaga); // Reinicia el temporizador de rafaga del PCB
    }
    proceso->desalojado_x_sjf = false;
    
    log_debug(main_log, "Enviado PID %d y PC %d al CPU", proceso->pid, proceso->pc);
    op_code cod = recibir_cop(socket_dispatch);
    if(cod != OK){
        log_error(main_log, "Error al recibir respuesta del CPU al enviar PID %d y PC %d, llego codigo %d", proceso->pid, proceso->pc, cod);
        abort(); //Termina el proceso para no causar un loop infinito de reintentos
    } else {
        log_debug(main_log, "Respuesta OK recibida del CPU para PID %d, proceso se puso a ejecutar exitosamente", proceso->pid);
    }
}
//Quita un proceso de la cola de READY y lo agrega a la cola de EJECUCION bajo el ID de CPU especificado.
//Retorna el proceso que se ha movido a ejecución.
t_PCB* pasar_proceso_de_ready_a_ejecucion(int indiceReady, int idCPU) {

    t_PCB* proceso = mtx_list_get(cola_ready, indiceReady, &mtxAccesoReady);
    mtx_remover_proceso_de_cola(cola_ready, indiceReady, &mtxAccesoReady); //Quita el proceso de la cola de READY

    agregar_proceso_a_ejecucion(proceso, idCPU);
    log_info(main_log, "PID: %d pasó de READY a EXEC", proceso->pid);
    return proceso;
}

