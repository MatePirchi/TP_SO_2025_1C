#include "../include/main.h"

t_list* LISTA_HILOS;
t_config_cpu* CPU_CFG;

static t_config_cpu* initialize_cfg() {
    t_config_cpu* cfg = malloc(sizeof(t_config_cpu));
    cfg->IP_MEMORIA = NULL;
    cfg->IP_KERNEL = NULL;
    cfg->REEMPLAZO_TLB = NULL;
    cfg->REEMPLAZO_CACHE = NULL;
    cfg->LOG_LEVEL = NULL;
    return cfg;
}

int main(int argc, char* argv[]) {
    char* pathConfig;
    int idCPU;
    bool mostrar_consola = false;
    if(argc < 2) { //Rompera la ejecucion si no se pasa el parametro necesario
        pathConfig = "cpuMTL.config";
        idCPU = 1;
        printf("\n\nUSANDO VALORES PREDETERMINADOS\n\n");
    }
    else if(argc < 3){//Rompera la ejecucion si no se pasan los parametros necesarios
        fprintf(stderr, "Cantidad de parametros incorrectos (dio %d), Uso: %s <ruta_configuracion> <idCPU>\n", argc, argv[0]);
        return EXIT_FAILURE;
    }
    else {
        pathConfig = argv[1];
        idCPU = atoi(argv[2]);
    }

    if( argc == 4) {
        mostrar_consola = true;
    }

    

    CPU_CFG = initialize_cfg();
    
    LISTA_HILOS = list_create();
    if (!cargar_configuracion(CPU_CFG, pathConfig)) {
        printf("Error al cargar configuracion de CPU\n");
        inicializar_loggers(LOG_LEVEL_ERROR, idCPU, mostrar_consola);
        log_error(cpu_log, "Error al cargar configuracion de CPU");
        cerrar_programa(cpu_log, CPU_CFG);
        return EXIT_FAILURE;
    }

    inicializar_loggers(string_a_log_level(CPU_CFG->LOG_LEVEL),idCPU, mostrar_consola);

    int memoria_fd, kernel_d_fd, kernel_i_fd;
    log_debug(cpu_log, "Iniciando CPU con ID: %d", idCPU);
    if(!generar_conexiones(&memoria_fd, &kernel_d_fd, &kernel_i_fd, CPU_CFG, idCPU)) {
        log_error(cpu_log, "Error al generar conexiones");
        cerrar_programa(cpu_log, CPU_CFG);
        return EXIT_FAILURE;
    }
    inicializar_cache();
    inicializar_tlb();
    cargar_sockets(memoria_fd, kernel_d_fd, kernel_i_fd); // Cargar los sockets para el ciclo de instrucciones
    // Crear un hilo para manejar el dispatch
    pthread_t hilo;
    if (pthread_create(&hilo, NULL, (void*)atender_kernel_dispatch, (void*)(intptr_t)kernel_d_fd) != 0) {
        log_error(cpu_log, "Error al crear hilo para manejar cliente");
        cerrar_programa(cpu_log, CPU_CFG);
    }
    pthread_detach(hilo); 
    // Agregar el hilo a la lista de hilos
    list_add(LISTA_HILOS, (void*)(intptr_t)hilo);

    while(1) {
        //espera interrupciones
        escuchar_interrupt(kernel_i_fd);
        
    }

    cerrar_programa(cpu_log, CPU_CFG);

	return EXIT_SUCCESS;
}