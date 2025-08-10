#include "../include/manejo_de_io.h"
t_list* listaIOs;//Lista de IOs

void iniciar_lista_IOs(){
    listaIOs = list_create();
    
}

void esperar_conexion_IO(void* args){
    int socket_escucha = *(int*)args;
    log_debug(main_log, "Esperando conexiones de IOs...");
    while (1) {
        int socket_conexion = esperar_cliente(main_log, "IO", socket_escucha);
        if (socket_conexion != -1) {
            if(recibir_cop(socket_conexion) != NUEVA_IO){
                log_error(main_log, "No se recibio el codigo de operacion NUEVA_IO");
                close(socket_conexion);
            }
            else{
                pthread_t hilo;
                pthread_create(&hilo, NULL, recibir_IO_y_guardar_referencia, (void*)&socket_conexion);
                pthread_detach(hilo);
            }
        }
        else {
            log_error(main_log, "Error al aceptar conexion de IO");
            usleep(1000000); // Espera un segundo antes de intentar aceptar otra conexion
        }
    }
}

//Recibe un mensaje de un IO que indica su nombre y lo agrega a la lista de IOs
void* recibir_IO_y_guardar_referencia(void* arg1){
	int socket_conexion = *(int*)arg1;
    if(listaIOs == NULL){
        iniciar_lista_IOs();
    }
	char* nombreIO;
    t_buffer* buffer = NULL; 
    if(!recibir_buffer(socket_conexion, &buffer)){
        log_error(main_log, "Error al recibir el buffer del IO");
        return NULL;
    }
    leer_string(buffer, &nombreIO);
    destruir_buffer(buffer);
	if (nombreIO == NULL){
        log_error(main_log, "No se pudo recibir el nombre del IO");
        return NULL;
	}
    log_debug(main_log, "Nombre del IO recibido: %s", nombreIO);
    agregar_IO_a_lista(nombreIO, socket_conexion);
    //listar_nombres_e_instacias_IO();
    free(nombreIO);
    return NULL;
}

//Busca un tipo de IO en la lista de IOs y lo retorna
//Si no existe, devuelve NULL
t_io* buscar_tipo_IO(char* nombreIO){
    bool _es_igual_a_nombreIO(void* ptr) {//closure definido para find de la lista de tipos de IO
        t_io* io = (t_io*) ptr;
        return string_equals_ignore_case(io->nombreIO, nombreIO);
    };
    pthread_mutex_lock(&mtxAccesoListaIO); //Asegura acceso exclusivo a la lista de IOs
        t_io* ioBuscada = list_find(listaIOs, _es_igual_a_nombreIO);
    pthread_mutex_unlock(&mtxAccesoListaIO); //Libera el acceso a la lista de IOs
    return ioBuscada;
}

//Agrega una nueva instancia de IO a la lista de IOs
//Si no existe el tipo de IO, lo crea y luego agrega la instancia
//Si existe, agrega la instancia a la lista de instancias de IO
void agregar_IO_a_lista(char* nombreIO, int socketIO){
    t_io* ioBuscado = buscar_tipo_IO(nombreIO);
    if ( ioBuscado == NULL){ //Si no existe el tipo de IO, lo crea
        t_io* nuevoTipoIO = malloc(sizeof(t_io));

        nuevoTipoIO->nombreIO = string_duplicate(nombreIO);
        nuevoTipoIO->listaInstanciasIO = list_create();
        nuevoTipoIO->procsBloqueados = list_create(); //Inicializa la lista de procesos bloqueados
        sem_init(&(nuevoTipoIO->smfCantIOLibres), 0, 0); //Inicializa el semaforo de IOs libres

        pthread_mutex_lock(&mtxAccesoListaIO);
            int indiceTipoIO = list_add(listaIOs, (void*)nuevoTipoIO);
            ioBuscado = list_get(listaIOs, indiceTipoIO);
        pthread_mutex_unlock(&mtxAccesoListaIO);
    }
    if(ioBuscado->listaInstanciasIO == NULL){
        log_error(main_log, "La lista de instancias de IO es NULL, no se puede agregar la instancia, nombreIO: %s, socketIO: %d", nombreIO, socketIO);
        return;
    }
    send_codigo_op(socketIO, OK); //Envia el OK al IO

    t_instanciaIO* nuevaInstanciaIO = malloc(sizeof(t_instanciaIO));
    nuevaInstanciaIO->estaLibre = true;
    nuevaInstanciaIO->socketIO = socketIO;

    pthread_mutex_lock(&mtxAccesoListaIO);
        list_add(ioBuscado->listaInstanciasIO, (void*)nuevaInstanciaIO);
    pthread_mutex_unlock(&mtxAccesoListaIO);

    log_debug(main_log, "Se agrego una nueva instancia de IO de nombre %s", nombreIO);
    sem_post(&(ioBuscado->smfCantIOLibres)); //Aumenta el semaforo de IOs libres
}

void io_agregar_proceso_a_bloqueado(void* proceso, t_io* ioBuscado){
    pthread_mutex_lock(&mtxAccesoListaIO);
        list_add(ioBuscado->procsBloqueados, proceso); //Agrega el proceso a la lista de procesos bloqueados del IO
    pthread_mutex_unlock(&mtxAccesoListaIO);
    log_debug(main_log, "Se agrego un proceso a la lista de bloqueados del IO %s", ioBuscado->nombreIO);
}

void io_quitar_proceso_de_bloqueado(void* proceso, t_io* ioBuscado){
    pthread_mutex_lock(&mtxAccesoListaIO);
        list_remove_element(ioBuscado->procsBloqueados, proceso); //Quita el proceso de la lista de procesos bloqueados del IO
    pthread_mutex_unlock(&mtxAccesoListaIO);
    log_debug(main_log, "Se quito el proceso un de la lista de bloqueados del IO %s", ioBuscado->nombreIO);
}

t_instanciaIO *buscar_instancia_libre(t_io *ioBuscado)
{
    bool _es_libre(void* ptr) { //closure definido para filter de la lista de instancias de IO
        t_instanciaIO* instancia = (t_instanciaIO*) ptr;
        return instancia->estaLibre;
    };
    t_instanciaIO* instanciaBuscada = NULL;
    pthread_mutex_lock(&mtxAccesoListaIO); //Asegura acceso exclusivo a la lista de IOs
        instanciaBuscada = list_find(ioBuscado->listaInstanciasIO, _es_libre);
    pthread_mutex_unlock(&mtxAccesoListaIO); //Libera el acceso a la lista de IOs
    return instanciaBuscada;
}

//Envia una solicitud de IO al socket "socketIO" con el tiempo de sleep "tiempoSleep"
//No verifica si IO esta libre, usar funcion "enviar_Solicitud_a_IO_disponible" para eso
bool enviar_solicitud_IO_a_socket(int socketIO, uint32_t tiempoSleep, int pid){
    t_buffer* buffer = crear_buffer(sizeof(uint32_t)*2);
    agregar_uint32_a_buffer(buffer, tiempoSleep); // Agregar el tiempo de sleep
    agregar_uint32_a_buffer(buffer, pid); // Agregar un offset de 0 (no se usa en este caso)
    crear_paquete_y_enviar(buffer, socketIO, ESPERA_IO);
    destruir_buffer(buffer);
    if (recibir_cop(socketIO) != OK){
        log_error(main_log, "respuesta invalida del IO");
        return false;
    }

    return true;
}

//Encuentra un IO libre de tipo "nombreIO" y le envia una solicitud de IO de "tiempoSleep" milisegundos
//Retorna true si se envio la solicitud de IO y esta se cumplio, si no hay instancias libres se queda esperando, retorna false en errores
bool enviar_solicitud_a_IO_disponible(t_io* ioBuscado, uint32_t tiempoSleep, int pid){
    if(list_is_empty(ioBuscado->listaInstanciasIO)){
        log_error(main_log, "No hay instancias de IO de nombre %s", ioBuscado->nombreIO);
        return false;
    }
    sem_wait (&ioBuscado->smfCantIOLibres); //Disminuye el semaforo de IOs libres
    t_instanciaIO* instanciaBuscada = buscar_instancia_libre(ioBuscado);
    if (instanciaBuscada == NULL){ //Si no se encuentra una instancia libre (habiendo ya pasado el semaforo), significa que hubo un error con el semaforo
        log_error(main_log, "No se encontro una instancia libre de IO de nombre %s, a pesar de que el semaforo del mismo indique lo contrario", ioBuscado->nombreIO);
        return false;
    }
    instanciaBuscada->estaLibre = false;

    log_debug(main_log, "Se envio una solicitud IO de %d milisegundos", tiempoSleep); //Definir mutex? o semaforo?
    log_debug(main_log, "Enviando solicitud de IO a instancia de socket %d del IO %s", instanciaBuscada->socketIO, ioBuscado->nombreIO);
    if (!enviar_solicitud_IO_a_socket(instanciaBuscada->socketIO, tiempoSleep, pid)){
        instanciaBuscada->estaLibre = true;
        log_info(main_log, "Fallo al enviar solicitud de IO a instancia de socket %d del IO %s, quitando instancia de lista", instanciaBuscada->socketIO, ioBuscado->nombreIO);
        quitar_instancia_IO(ioBuscado, instanciaBuscada);
        return false;
    }
    instanciaBuscada->estaLibre = true;
    sem_post(&ioBuscado->smfCantIOLibres); //Aumenta el semaforo de IOs libres
    return true;
}


//Lista todos los tipos de IOs y sus instancias
//Funcion de debug para ver el estado de los IOs
void listar_nombres_e_instacias_IO(){
    log_debug(main_log, "Lista de IOs:");
    
    void _leer_lista_instancias(void* ptr) {
        t_instanciaIO* instancia = (t_instanciaIO*) ptr;
        log_debug(main_log, "   ---Socket IO: %d ---Esta libre: %s", instancia->socketIO , instancia->estaLibre ? "true" : "false");
    };
    
    void _leer_lista_nombres(void* ptr) {
        t_io* io = (t_io*) ptr;
        log_debug(main_log, "Nombre IO: %s", io->nombreIO);
        list_iterate(io->listaInstanciasIO, _leer_lista_instancias);
    };
    list_iterate(listaIOs, _leer_lista_nombres);
    
}

void quitar_instancia_IO(t_io* ioBuscado, t_instanciaIO* instanciaBuscada){
    pthread_mutex_lock(&mtxAccesoListaIO);
        if (list_remove_element(ioBuscado->listaInstanciasIO, instanciaBuscada)) {
            free(instanciaBuscada);
            log_trace(main_log, "Se quito una instancia del IO %s", ioBuscado->nombreIO);
        } else {
            log_error(main_log, "No se encontro la instancia del IO %s", ioBuscado->nombreIO);
        }
    pthread_mutex_unlock(&mtxAccesoListaIO);
}






