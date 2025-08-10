#include "../include/init_kernel.h"

void cerrar_programa(t_config_KERNEL* cfg, t_list* LISTA_HILOS) {
    destruir_semaforos();
    destruir_colas();
    log_destroy(main_log);
    free(cfg->IP_MEMORIA);
    free(cfg->PUERTO_MEMORIA);
    free(cfg->PUERTO_ESCUCHA_DISPATCH);
    free(cfg->PUERTO_ESCUCHA_INTERRUPT);
    free(cfg->PUERTO_ESCUCHA_IO);
    free(cfg->ALGORITMO_CORTO_PLAZO);
    free(cfg->ALGORITMO_INGRESO_A_READY);
    free(cfg->LOG_LEVEL);
    free(cfg);
    void _liberar_hilo(void* hilo) {
        pthread_cancel(*(pthread_t*)hilo);
        pthread_join(*(pthread_t*)hilo, NULL);
    }
    list_destroy_and_destroy_elements(LISTA_HILOS, _liberar_hilo);
    

    rl_clear_history();
}

uint8_t generar_conexion(int* memoria_fd, t_config_KERNEL* cfg) {
    *memoria_fd = crear_conexion(
            main_log,
            "MEMORIA",
            cfg->IP_MEMORIA,
            cfg->PUERTO_MEMORIA
    );

    bool conexion_exitosa = (*memoria_fd != 0);
    close(*memoria_fd); // Cerrar la conexión inmediatamente, ya que solo se necesita para verificar la conexión
    return conexion_exitosa;
}

uint8_t cargar_configuracion(t_config_KERNEL* config, char* pathConfig) {
    t_config* cfg = config_create(pathConfig);

    if(cfg == NULL) {
        printf("No se encontro kernel.config en el path %s\n", pathConfig);
        return 0;
    }
    char* properties[] = {
        "IP_MEMORIA",
        "PUERTO_MEMORIA",
        "PUERTO_ESCUCHA_DISPATCH",
        "PUERTO_ESCUCHA_INTERRUPT",
        "PUERTO_ESCUCHA_IO",
        "ALGORITMO_CORTO_PLAZO",
        "ALGORITMO_INGRESO_A_READY",
        "ALFA",
        "ESTIMACION_INICIAL",
        "TIEMPO_SUSPENSION",
        "LOG_LEVEL",
        NULL
    };

    // Falta alguna propiedad
    if(!config_has_all_properties(cfg, properties)) {
        printf("Propiedades faltantes en el archivo de configuracion");
        config_destroy(cfg);
        return 0;
    }
	


    config->IP_MEMORIA = strdup(config_get_string_value(cfg, "IP_MEMORIA"));
    config->PUERTO_MEMORIA = strdup(config_get_string_value(cfg, "PUERTO_MEMORIA"));
    config->PUERTO_ESCUCHA_DISPATCH = strdup(config_get_string_value(cfg, "PUERTO_ESCUCHA_DISPATCH"));
    config->PUERTO_ESCUCHA_INTERRUPT = strdup(config_get_string_value(cfg, "PUERTO_ESCUCHA_INTERRUPT"));
    config->PUERTO_ESCUCHA_IO = strdup(config_get_string_value(cfg, "PUERTO_ESCUCHA_IO"));
    config->ALGORITMO_CORTO_PLAZO = strdup(config_get_string_value(cfg, "ALGORITMO_CORTO_PLAZO"));
    config->ALGORITMO_INGRESO_A_READY = strdup(config_get_string_value(cfg, "ALGORITMO_INGRESO_A_READY"));
    config->ALFA = config_get_int_value(cfg, "ALFA");
    config->ESTIMACION_INICIAL = config_get_int_value(cfg, "ESTIMACION_INICIAL");
    config->TIEMPO_SUSPENSION = config_get_int_value(cfg, "TIEMPO_SUSPENSION");
    config->LOG_LEVEL = strdup(config_get_string_value(cfg, "LOG_LEVEL"));

    printf("Archivo de configuracion cargado correctamente\n");

    config_destroy(cfg);

    return 1;
}