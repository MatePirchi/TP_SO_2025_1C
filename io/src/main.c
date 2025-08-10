#include "../../utils/include/protocolo.h"
#include "../../utils/include/sockets.h"

bool recibir_pedido_IO(int socket_conexion, uint32_t* tiempoSleep, uint32_t* pid, t_log* loggerIO);

int main(int argc, char* argv[]) {
	char* nombreIO = "Disco";//argv[1];
	int numeroIO = 1;//atoi(argv[2]);
	char nombre_log[256], nombre_proceso[256];
    snprintf(nombre_log, sizeof(nombre_log), "io_%s_%d.log", nombreIO, numeroIO);
    snprintf(nombre_proceso, sizeof(nombre_proceso), "IO%s%d", nombreIO, numeroIO);

	t_log* loggerIO = log_create(nombre_log, nombre_proceso, 0, LOG_LEVEL_INFO);;
	log_debug(loggerIO, "\n----------Inicio de Log IO----------\n");

	log_debug(loggerIO, " - Inicio de IO - ");
	log_debug(loggerIO, "Nombre del IO: %s", nombreIO);
	t_config* ioConfig = config_create("IO.config");
	if (ioConfig == NULL){
		log_error(loggerIO, "No se pudo abrir el archivo de configuracion");
		return -1;
	}
	char* ipKernel = config_get_string_value(ioConfig, "IP_KERNEL");
	char* puertoKernel = config_get_string_value(ioConfig, "PUERTO_KERNEL");

	int socket_conexion = crear_conexion(loggerIO, "KERNEL",ipKernel,puertoKernel);
	if (socket_conexion == 0){
		log_error(loggerIO, "No se pudo conectar al kernel");
		return -1;
	}
	log_debug(loggerIO, "Conectado al kernel");


	//Envio el nombre del IO al kernel
	enviar_string(nombreIO, socket_conexion, NUEVA_IO); //Envia el nombre del IO al kernel
	log_debug(loggerIO, "Enviado nombre del IO al kernel: %s", nombreIO);
	if(recibir_cop(socket_conexion)!= OK){ //Recibe el codigo de operacion OK del kernel
		log_error(loggerIO, "No se recibio el codigo de operacion OK del kernel");
		close(socket_conexion);
		return -1;
	}


	while (1){
		log_debug(loggerIO, "Esperando solicitud");
		uint32_t tiempoSleep, pid;
		if (!recibir_pedido_IO(socket_conexion, &tiempoSleep, &pid, loggerIO)) {
			log_error(loggerIO, "Error al recibir pedido de IO");
			return -1;
		}
		if(tiempoSleep <= 0){
			log_error(loggerIO, "No se recibio numero correctamente");
			break;
		}
		log_info(loggerIO, "##PID: %d - Inicio de IO - Tiempo: %d", pid, tiempoSleep);
		usleep(tiempoSleep*1000);//Multiplico por 1000 para pasar de milisegundos a microsegundos (usleep acepta microsegundos)
		log_info(loggerIO, "##PID: %d - Fin de IO", pid);
		send_codigo_op(socket_conexion, OK); //Envia el OK al kernel
	}
	config_save(ioConfig);
	log_destroy(loggerIO);
	config_destroy(ioConfig);
	log_debug(loggerIO, " - Fin de IO");
    return 0;
}

bool recibir_pedido_IO(int socket_conexion, uint32_t* tiempoSleep, uint32_t* pid, t_log* loggerIO) {
	op_code cod = recibir_cop(socket_conexion); //Recibe el codigo de operacion del kernel
	if (cod != ESPERA_IO) {
		log_error(loggerIO, "Codigo de operacion inesperado, se recibio: %d, se esperaba: %d", cod, ESPERA_IO);
		close(socket_conexion);
		return false;
	}
	t_buffer* buffer = NULL;
	recibir_buffer(socket_conexion, &buffer); //Recibe el buffer del kernel
	if (buffer == NULL) {
		log_error(loggerIO, "Error al recibir el buffer del kernel");
		close(socket_conexion);
		return false;
	}
	uint32_t tiempo, id;
	leer_uint32(buffer, &tiempo); //Lee el tiempo de sleep del
	leer_uint32(buffer, &id); //Lee el pid del proceso
	destruir_buffer(buffer); //Libera el buffer
	*tiempoSleep = tiempo; //Asigna el tiempo de sleep
	*pid = id; //Asigna el pid
	return true;
}