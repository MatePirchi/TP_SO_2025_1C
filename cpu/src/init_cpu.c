#include "../include/init_cpu.h"

void cerrar_programa(t_log* main_log, t_config_cpu* config) {
    log_destroy(main_log);

    free(config->IP_MEMORIA);
    free(config->IP_KERNEL);
    free(config->REEMPLAZO_TLB);
    free(config->REEMPLAZO_CACHE);
    free(config->LOG_LEVEL);
    free(config);

    rl_clear_history();
}

uint8_t generar_conexiones(int* memoria_fd, int* kernel_d_fd, int* kernel_i_fd, t_config_cpu* config, int idCPU) {
    conectar_a_memoria(memoria_fd,config);
    conectar_a_kernel(kernel_d_fd,kernel_i_fd, config, idCPU);
    log_debug(cpu_log, "Conexiones establecidas: Memoria FD: %d, Kernel Dispatch FD: %d, Kernel Interrupt FD: %d", *memoria_fd, *kernel_d_fd, *kernel_i_fd);
    return (memoria_fd && kernel_d_fd && kernel_i_fd);
}

void conectar_a_memoria(int* memoria_fd, t_config_cpu *config){
    char* port_memoria = string_itoa(config->PUERTO_MEMORIA);
    *memoria_fd = crear_conexion(cpu_log,"MEMORIA",config->IP_MEMORIA,port_memoria);
    if(*memoria_fd < 0) {
        log_error(cpu_log,"Error al generar conexion con memoria");
        exit(EXIT_FAILURE);
    }
    send_codigo_op(*memoria_fd, NUEVA_CPU); // Envio a Memoria el id de la CPU
    if(recibir_cop(*memoria_fd) != OK){ // Espero el OK de
        log_error(cpu_log, "Error en la conexion con Memoria");
        exit(EXIT_FAILURE);
    }
    cargar_datos_memoria(recibir_numero(*memoria_fd)); // Recibo el tamanio de la memoria
    free(port_memoria);
    return;
}

void conectar_a_kernel(int* kernel_d_fd, int* kernel_i_fd, t_config_cpu *config, int idCPU){
    conectar_a_kernel_dispatch(kernel_d_fd, config);
    enviar_numero(*kernel_d_fd, idCPU, NUEVA_CPU);   //Envio a Kernel el id de la CPU
    
    if(recibir_cop(*kernel_d_fd) != OK){ //Espero el OK de Kernel
        log_error(cpu_log, "Error en la conexion con Kernel");
        exit(EXIT_FAILURE);
    }
    conectar_a_kernel_interrupt(kernel_i_fd, config); //Me conecto a Kernel Interupt
    enviar_numero(*kernel_i_fd, idCPU, NUEVA_CPU);  //Confirmo id de la CPU en Interrupt
    if(recibir_cop(*kernel_d_fd) != OK){ //Espero el OK de Kernel
        log_error(cpu_log, "Error en la conexion con Kernel");
        exit(EXIT_FAILURE);
    }
}


void conectar_a_kernel_interrupt(int* kernel_i_fd, t_config_cpu *config){
    char* port_kernel_i = string_itoa(config->PUERTO_KERNEL_INTERRUPT);
    *kernel_i_fd = crear_conexion(cpu_log,"KERNEL_INTERRUPT",config->IP_KERNEL,port_kernel_i);

    if(*kernel_i_fd < 0){
        log_error(cpu_log,"Error al generar conexion con kernel interrupt");
        exit(EXIT_FAILURE);
    }
    free(port_kernel_i);
}

uint8_t conectar_a_kernel_dispatch(int* kernel_d_fd, t_config_cpu *config){
    char* port_kernel_d = string_itoa(config->PUERTO_KERNEL_DISPATCH);
    *kernel_d_fd = crear_conexion(cpu_log,"KERNEL_DISPATCH",config->IP_KERNEL,port_kernel_d);
    if(*kernel_d_fd < 0){
        log_error(cpu_log,"Error al generar conexion con kernel dispatch");
        exit(EXIT_FAILURE);
    }
    free(port_kernel_d);
    return *kernel_d_fd;
}


uint8_t cargar_configuracion(t_config_cpu* configcpu, char* pathConfig) {
    t_config* config = config_create(pathConfig);

    if(config == NULL) {
        printf("No se encontro cpu.config");
        return 0;
    }

    char* properties[] = {
        "IP_MEMORIA",
        "PUERTO_MEMORIA",
        "IP_KERNEL",
        "PUERTO_KERNEL_DISPATCH",
        "PUERTO_KERNEL_INTERRUPT",
        "ENTRADAS_TLB",
        "REEMPLAZO_TLB",
        "ENTRADAS_CACHE",
        "REEMPLAZO_CACHE",
        "RETARDO_CACHE",
        "LOG_LEVEL",
        NULL
    };

    // Falta alguna propiedad
    if(!config_has_all_properties(config, properties)) {
        printf("Propiedades faltantes en el archivo de configuracion");
        config_destroy(config);
        return 0;
    }

    configcpu->IP_MEMORIA = strdup(config_get_string_value(config, "IP_MEMORIA"));
    configcpu->PUERTO_MEMORIA = config_get_int_value(config, "PUERTO_MEMORIA");
    configcpu->IP_KERNEL = strdup(config_get_string_value(config, "IP_KERNEL"));
    configcpu->PUERTO_KERNEL_DISPATCH = config_get_int_value(config, "PUERTO_KERNEL_DISPATCH");
    configcpu->PUERTO_KERNEL_INTERRUPT = config_get_int_value(config, "PUERTO_KERNEL_INTERRUPT");
    configcpu->ENTRADAS_TLB = config_get_int_value(config, "ENTRADAS_TLB");
    configcpu->REEMPLAZO_TLB = strdup(config_get_string_value(config, "REEMPLAZO_TLB"));
    configcpu->ENTRADAS_CACHE = config_get_int_value(config, "ENTRADAS_CACHE");
    configcpu->REEMPLAZO_CACHE = strdup(config_get_string_value(config, "REEMPLAZO_CACHE"));
    configcpu->RETARDO_CACHE = config_get_int_value(config, "RETARDO_CACHE");
    configcpu->LOG_LEVEL= strdup(config_get_string_value(config, "LOG_LEVEL"));


    printf("Archivo de configuracion cargado correctamente");

    config_destroy(config);

    return 1;
}