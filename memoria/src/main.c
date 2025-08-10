#include "../include/main.h"

int memoria_server;

int main(int argc, char* argv[]) {
    bool mostrar_consola = false;
    char* ruta_configuracion = argv[1];
    if (argc < 2) {
        printf("\n\n usando predeterminado \n\n");
        ruta_configuracion = "memoriaMCT.config";
    }
    if( argc == 3 ) {
        mostrar_consola = argv[2];
    }

    inicializar_memoria(ruta_configuracion, mostrar_consola);
    inicializar_swap();

    char* puerto_str = string_itoa(memoria.puerto_escucha);
    memoria_server = iniciar_servidor(logger, SERVERNAME, NULL, puerto_str);
    free(puerto_str); 
    
    while (server_escuchar(SERVERNAME, memoria_server) == 1);

    liberar_conexion(&memoria_server);
    cerrar_programa();

    return EXIT_SUCCESS;
}
