
#include "../include/main.h"

#define MODULENAME "KERNEL"

t_list* LISTA_HILOS;
t_config_KERNEL* KERNEL_CFG;

static t_config_KERNEL* initialize_cfg() {
    t_config_KERNEL* cfg = malloc(sizeof(t_config_KERNEL));
    cfg->IP_MEMORIA = NULL;
    cfg->PUERTO_MEMORIA = NULL;
    cfg->PUERTO_ESCUCHA_DISPATCH = NULL;
    cfg->PUERTO_ESCUCHA_INTERRUPT = NULL;
    cfg->PUERTO_ESCUCHA_IO = NULL;
    cfg->ALGORITMO_CORTO_PLAZO = NULL;
    cfg->ALGORITMO_INGRESO_A_READY = NULL;
    cfg->LOG_LEVEL = NULL;
    return cfg;
}

int main(int argc, char* argv[]) { //➜ ~ ./bin/kernel [archivo_pseudocodigo] [tamanio_proceso] [...args]
    char* pathConfig = NULL;
    char* pathPseudPrim = NULL;
    int tamanioPrim = -1;
    bool mostrar_consola = false;
    if(argc < 2){ // Si solo se pasa el path de configuracion, se usa un pseudocodigo y tamanio por defecto
        printf("\n\nUSANDO VALORES PREDETERMINADOS\n\n");
        pathConfig = "./kernelMCT.config";
        pathPseudPrim = "MEMORIA_BASE";
        tamanioPrim = 256;
    }
    else if(argc < 4){//Rompera la ejecucion si no se pasan los parametros necesarios
        fprintf(stderr, "Cantidad de parametros incorrectos (dio %d), Uso: %s <ruta_configuracion> <ruta_pseudocodigo> <tamanio_proceso>\n", argc, argv[0]);
        return EXIT_FAILURE;
    }
    else{
        pathConfig = argv[1];
        pathPseudPrim = argv[2];
        tamanioPrim = atoi(argv[3]);
    }
    if(argc == 5){
        mostrar_consola = true;
    }

    KERNEL_CFG = initialize_cfg();
    if(!cargar_configuracion(KERNEL_CFG, pathConfig)){
        error_show("No se pudo cargar la configuracion del kernel");
        inicializar_logs(LOG_LEVEL_ERROR, mostrar_consola);
        log_error(main_log, "No se pudo cargar la configuracion del kernel");
        cerrar_programa(KERNEL_CFG, LISTA_HILOS);
        return EXIT_FAILURE;
    }
    if(!inicializar_logs(string_a_log_level(KERNEL_CFG->LOG_LEVEL), mostrar_consola)){
        error_show("No se pudo inicializar el logger principal");
        return EXIT_FAILURE;
    }

    
    LISTA_HILOS = list_create();

    

    // Mirar el return code de cargar_configuracion
    int memoria_fd;
    int fd_dispatch = iniciar_servidor(main_log, "DISPATCH", NULL, KERNEL_CFG->PUERTO_ESCUCHA_DISPATCH);
    int fd_interrupt = iniciar_servidor(main_log, "INTERRUPT", NULL, KERNEL_CFG->PUERTO_ESCUCHA_INTERRUPT);
    int fd_io = iniciar_servidor(main_log, "IO", NULL, KERNEL_CFG->PUERTO_ESCUCHA_IO);

    if (fd_dispatch == -1 || fd_interrupt == -1 || fd_io == -1) {
        log_error(main_log, "Error al iniciar el servidor de KERNEL");
        cerrar_programa(KERNEL_CFG, LISTA_HILOS);
        return EXIT_FAILURE;
    }
    
    if(!generar_conexion(&memoria_fd, KERNEL_CFG)) {
        cerrar_programa(KERNEL_CFG, LISTA_HILOS);
        return EXIT_FAILURE;
    }
    guardar_socket_escucha_interrupt(fd_interrupt);
    
    pthread_t hilo_controlador_io;
    pthread_t hilo_dispatch;
    pthread_create(&hilo_dispatch,NULL, (void*) escuchar_dispatch, (void*)&fd_dispatch);
    pthread_create(&hilo_controlador_io, NULL, (void*) esperar_conexion_IO, (void*)&fd_io);
    list_add(LISTA_HILOS, &hilo_controlador_io);
    list_add(LISTA_HILOS, &hilo_dispatch);
    
    pthread_t hilo_planificador_largo;
    pthread_t hilo_finalizador_procs;
    pthread_t hilo_planificador_corto;

    inicializar_semaforos();
    inicializar_colas();
    //Esto lo pide el enunciado
    printf("Planificador de Largo Plazo en estado STOP.\n");
    printf("Presione ENTER para iniciar la planificación...\n");
    getchar(); // Espera un ENTER del usuario
    

    iniciar_hilo_planificador_largo(&hilo_planificador_largo, &hilo_finalizador_procs);
    list_add(LISTA_HILOS, &hilo_planificador_largo);
    list_add(LISTA_HILOS, &hilo_finalizador_procs);

    iniciar_hilo_planificador_corto(&hilo_planificador_corto);
    list_add(LISTA_HILOS, &hilo_planificador_corto);


    inicializar_planificacion(pathPseudPrim, tamanioPrim);

    printf("Planificación de Largo Plazo INICIADA.\n");

    printf("Presione ENTER para finalizar el programa...\n");
    getchar(); // Espera un ENTER del usuario para finalizar

    
    cerrar_programa(KERNEL_CFG, LISTA_HILOS);

	return EXIT_SUCCESS;
}