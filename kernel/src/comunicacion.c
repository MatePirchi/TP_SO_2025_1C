#include "../include/comunicacion.h"

int socket_escucha_interrupt;
bool hubo_desalojo = false;


typedef struct {
    t_CPUdisp* cpu;
    t_PCB* proceso;
    char* server_name;
} t_procesar_conexion_args;


//Falta estructura para manejar conexiones a interrupt y io



void procesar_conexion_dispatch(void* void_args) {
    t_procesar_conexion_args* args = (t_procesar_conexion_args*) void_args;
    t_CPUdisp* cpu = args->cpu; // Asignar la CPU a los argumentos
    t_PCB* proceso = args->proceso;
    char* server_name = args->server_name;
    free(args);

    // Mientras la conexion este abierta
    log_debug(main_log, "Escuchando CPU en el socket %d de dispatch para PID: %d",cpu->socket_dispatch, proceso ? proceso->pid : -1);
    op_code cop;
    t_buffer* buffer = NULL;
    while (cpu->socket_dispatch != -1) {

        if (recv(cpu->socket_dispatch, &cop, sizeof(op_code), 0) == 0) {
        	log_info(main_log, "DISCONNECT!");
            return;
        }
        //Si causa desalojo: se reciben los datos -> se manda interrupcion -> se recibe respuesta -> se hace lo pedido -> se finaliza el hilo
        switch (cop) {
            case ESPERA_IO: //Causa desalojo
                log_info(main_log, "## %d - Solicitó syscall: IO", proceso->pid);
                if(!recibir_buffer(cpu->socket_dispatch, &buffer)){
                    log_error(main_log, "Fallo al recibir el buffer de IO");
                    return;
                }
                manejar_interrupcion_y_quitar_de_ejec(cpu, proceso, "IO");
                agregar_proceso_a_bloqueado(proceso); //Bloquea el proceso y lo agrega a la cola de bloqueados
                hacer_pedido_IO(cpu->socket_dispatch, proceso, buffer);
                log_debug(main_log, "Syscall bloqueante realizada, dejando de escuchar dispatch para PID %d", proceso->pid);
                return;

            case INICIAR_PROC:
                log_info(main_log, "## %d - Solicitó syscall: INIT_PROC", proceso->pid);
                iniciar_proceso_por_cpu(cpu->socket_dispatch);
                break;

            case DUMP_MEM: //Causa desalojo
                log_info(main_log, "## %d - Solicitó syscall: DUMP_MEMORY", proceso->pid);
                if(!pid_recibido_es_valido(proceso, cpu->socket_dispatch)){
                    log_error(main_log, "Fallo al recibir el buffer de %s", "DUMP");
                    return;
                }
                manejar_interrupcion_y_quitar_de_ejec(cpu, proceso, "DUMP");
                agregar_proceso_a_bloqueado(proceso); //Bloquea el proceso y lo agrega a la cola de bloqueados
                log_info(main_log, "## %d - Bloqueado por DUMP_MEMORY", proceso->pid);
                enviar_pedido_DUMP_a_memoria(proceso);
                log_debug(main_log, "Syscall bloqueante realizada, dejando de escuchar dispatch para PID %d", proceso->pid);
                return;

            case EXIT_PROC: //causa desalojo
                log_info(main_log, "## %d - Solicitó syscall: EXIT", proceso->pid);
                if (!pid_recibido_es_valido(proceso, cpu->socket_dispatch)) {
                    return;
                }
                manejar_interrupcion_y_quitar_de_ejec(cpu, proceso, "EXIT");
                pasar_de_exec_exit(proceso);
                log_debug(main_log, "Syscall bloqueante realizada, dejando de escuchar dispatch para PID %d", proceso->pid);
                return;

            case INTERRUPCION: //Desalojado por el algoritmo
                log_debug(main_log, "Se recibio una interrupcion");
                recibir_rta_intrrpt(cpu->socket_dispatch, proceso, INTERRUPCION);
                buscar_y_quitar_PCB_de_ejec(proceso->pid);
                mtx_agregar_proceso_a_cola(cola_ready, proceso, &mtxAccesoReady, READY);
                post_smf_binario(&smfPlanifCorto);
                sem_post(&(cpu->smfEnvioInterrupt));
                log_debug(main_log, "Syscall bloqueante realizada, dejando de escuchar dispatch para PID %d", proceso->pid);
                return;
            // Errores
            case -1:
                log_debug(main_log, "Cliente desconectado de KERNEL...");
                return;
            default:
                log_error(main_log, "Se recibio un codigo de operacion desconocido: %d en el socket %d de dispatch", cop, cpu->socket_dispatch);
                return;
        }
    }

    log_warning(main_log, "El cliente se desconecto de %s server", server_name);
    return;
}

void guardar_socket_escucha_interrupt(int interrupt_server_fd) {
    socket_escucha_interrupt = interrupt_server_fd;
}

void manejar_interrupcion_y_quitar_de_ejec(t_CPUdisp* cpu, t_PCB* proceso, char* motivoDesalojo) {
    if (sem_trywait(&(cpu->smfEnvioInterrupt)) == 0) { //No se esta procesando una interrupcion
        log_trace(main_log, "Interrumpiendo y quitando de ejecucion el proceso PID %d por IO", proceso->pid);
        enviar_interrupcion_a_cpu(cpu->socket_interrupt, proceso->pid , motivoDesalojo);
        recibir_rta_intrrpt(cpu->socket_dispatch, proceso, recibir_cop(cpu->socket_dispatch));//La respuesta se envia por el dispatch
    }
    else{ //Se esta procesando una interrupcion
        log_trace(main_log, "Ya hay una interrupción pendiente, ignorando la nueva");
        recibir_rta_intrrpt(cpu->socket_dispatch, proceso, recibir_cop(cpu->socket_dispatch));
    }
    buscar_y_quitar_PCB_de_ejec(proceso->pid);
    proceso->estado = ESTADOS_TOTAL; //Para marcar que el proceso no esta en ejecucion
    sem_post(&(cpu->smfEnvioInterrupt));
}

void escuchar_dispatch(void* args) {
    int server_fd = *((int*) args);
    while (1){
        int cliente_socket = esperar_cliente(main_log, "DISPATCH", server_fd);
        if (cliente_socket != -1) {
            pthread_t hilo;
            op_code cop = recibir_cop(cliente_socket); // Espera el código de operación de la CPU
            if (cop != NUEVA_CPU) {
                log_error(main_log, "Se esperaba el codigo de operacion NUEVA_CPU, pero se recibio otro codigo: %d", cop);
            }
            t_guardar_cpu_args* args = malloc(sizeof(t_guardar_cpu_args));
            args->socketDispatch = cliente_socket;
            args->socketEscuchaInterrupt = socket_escucha_interrupt;
            pthread_create(&hilo, NULL, (void*) guardar_nueva_cpu, (void*) args);
            pthread_detach(hilo);
        }
    }
}

//Crea un hilo que espera pedidos de dispatch de el socket asociado al idCPU
void esperar_pedido_dispatch(t_CPUdisp* cpu, t_PCB* proceso) {
    t_procesar_conexion_args* args = malloc(sizeof(t_procesar_conexion_args));
    args->cpu = cpu; // Asignar la CPU a los argumentos
    args->proceso = proceso; // Asignar el proceso a los argumentos
    args->server_name = "DISPATCH";
    pthread_t hilo;
    pthread_create(&hilo, NULL, (void*) procesar_conexion_dispatch, (void*) args);
    pthread_detach(hilo);
    
}

void enviar_interrupcion_a_cpu(int socket_cpu, int pid, char* motivoDesalojo) {
    t_buffer* buffer = crear_buffer(sizeof(uint32_t)+sizeofStringAEnviar(motivoDesalojo));
    agregar_uint32_a_buffer(buffer, pid);
    agregar_string_a_buffer(buffer, motivoDesalojo);
    // Enviar el buffer al CPU con el opcode correspondiente
    crear_paquete_y_enviar(buffer, socket_cpu, INTERRUPCION);
    destruir_buffer(buffer);

    op_code cop = recibir_cop(socket_cpu);
    if (cop != OK) {
        log_error(main_log, "Error al enviar interrupcion a CPU %d, Respuesta: %d", socket_cpu, cop);

    } else {
        log_debug(main_log, "Interrupcion enviada a CPU de socket %d para PID %d por motivo: %s", socket_cpu, pid, motivoDesalojo);
    }
}

void recibir_rta_intrrpt(int socket_cpu, t_PCB* proceso, op_code cop) {
    if(cop != INTERRUPCION) {
        log_error(main_log, "Se esperaba el codigo de operacion INTERRUPCION(9), pero se recibio otro codigo %d", cop);
        return;
    }
    t_buffer* buffer = NULL;
    if (!recibir_buffer(socket_cpu, &buffer)) {
        log_error(main_log, "No se pudo recibir la respuesta de interrupción del CPU");
        return;
    }

    uint32_t pid, pcNuevo;
    char* motivoDesalojo = NULL;
    leer_uint32(buffer, &pid);
    leer_uint32(buffer, &pcNuevo);
    leer_string(buffer, &motivoDesalojo);
    destruir_buffer(buffer);
    
    log_debug(main_log, "Respuesta de interrupción recibida del CPU de socket %d para PID %d con motivo %s", socket_cpu, pid, motivoDesalojo);
    if(pid != proceso->pid) {
        log_error(main_log, "PID %d recibido de rta intrrpt no coincide con el PID del proceso %d", pid, proceso->pid);
        return;
    }
    proceso->pc = pcNuevo;
    free(motivoDesalojo);
}

bool pid_recibido_es_valido(t_PCB* proceso, int cliente_socket) {
    int pidNuevo = recibir_numero(cliente_socket);
    if (proceso->pid != pidNuevo) {
        log_error(main_log, "PID recibido %d no coincide con el PID del proceso %d", pidNuevo, proceso->pid);
        return false;
    }
    return true;
}