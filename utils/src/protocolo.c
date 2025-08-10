#include "../include/protocolo.h"

//aca van todos los mensajes q se van a enviar, 

op_code recibir_cop(int fd) {
    op_code cop;
    if(recv(fd, &cop, sizeof(op_code), 0) != 0)
        return cop;
    else {
        close(fd);
        return -1;
    }    
}

bool send_codigo_op(int fd, op_code cop) {
    if (send(fd, &cop, sizeof(op_code), 0) != sizeof(op_code)) {
        return false;
    }
    return true;
}

//Crea un paquete y lo envia al socket. Paquete contiene buffer y code_op
//RECORDAR DESTRUIR EL BUFFER CON "destruir_buffer(buffer)" SI NO SE LO USA MAS
void crear_paquete_y_enviar(t_buffer* buffer, int fdconexion, op_code codigo_operacion){
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = codigo_operacion;
	paquete->buffer = buffer;
	void* a_enviar = malloc(sizeof(op_code) + sizeof(uint32_t) + buffer->size); //Reservamos memoria para el codigo de operacion, el tamaño del buffer y el buffer en si

	int offset = 0;
	memcpy(a_enviar + offset, &(paquete->codigo_operacion), sizeof(op_code)); //Cargamos el codigo de operacion
	offset += sizeof(op_code);
	memcpy(a_enviar + offset, &(paquete->buffer->size), sizeof(uint32_t)); //Cargamos el tamaño del buffer
	offset += sizeof(uint32_t);
	memcpy(a_enviar + offset, paquete->buffer->stream, buffer->size); //Cargamos el buffer

	// Por ultimo enviamos
	send(fdconexion, a_enviar, sizeof(op_code) + sizeof(uint32_t) + buffer->size, 0);

	//liberamos toda la memoria
	free(paquete);
	free(a_enviar);
}


//Aloca memoria al buffer en "dest", y guarda ahi buffer enviado por "socket cliente".
//Retorna true en exito, false en error.
//Usar para recibir mensajes enviados por "crear_paquete_y_enviar_con_codigo_op()" cuando ya se recibio el code_op
bool recibir_buffer(int fd_conexion, t_buffer** dest){
	*dest = malloc(sizeof(t_buffer));
	t_buffer* buffer = *dest;
	buffer->offset = 0;
	// recibimos el tamaño del buffer
	if(recv(fd_conexion, &(buffer->size), sizeof(uint32_t), 0) != sizeof(uint32_t)){
        return false;
    }
	//Ahora el payload en si, reservamos memoria para el stream del buffer
	buffer->stream = malloc(buffer->size);
	//recibimos el stream del buffer
	if(recv(fd_conexion, buffer->stream, buffer->size, 0) != buffer->size){
        return false;
    }
	return true;
}

//Enviar mensaje a "socket_conexion". No hace falta que "char* mensaje" tenga memoria alocada
//Para recibir mensaje usar la funcion "recibir_string(int, char**)".
void enviar_string (char* mensaje, int socket_conexion, op_code codigo_operacion) {
	t_buffer* buffer = crear_buffer(sizeofStringAEnviar(mensaje)); //Reservamos espacio para el tamaño del string y el string en si
	agregar_string_a_buffer(buffer, mensaje); //Agregamos el string al buffer
	crear_paquete_y_enviar(buffer, socket_conexion, codigo_operacion);
	destruir_buffer(buffer); //liberamos memoria del buffer
}

// Recibe un mensaje enviado por "socket cliente", le aloca memoria y lo retorna. 
// Para enviar un mensaje, usar funcion "enviar_mensaje(char*, int, op_code)"
bool recibir_string(int socket_conexion, char** dest){
	t_buffer* buffer = NULL;
	bool err = recibir_buffer(socket_conexion, &buffer);
	leer_string(buffer, dest);
	destruir_buffer(buffer); //liberamos memoria
	return err;
}

void destruir_paquete(t_paquete* paquete){
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

void enviar_numero(int socket_conexion, uint32_t numero, op_code codigo_operacion) {
	send_codigo_op(socket_conexion, codigo_operacion);
	send(socket_conexion, &numero, sizeof(uint32_t), 0);
}

//Recibe un numero enviado por socket cliente y lo retorna. Para usar primero hay que recibir el código de operación con "recibir_cop(int fd)".
//Para enviar numero usar la funcion "enviar_numero(int, uint32_t, op_code)"
uint32_t recibir_numero(int socket_conexion) {
	uint32_t numero;
	recv(socket_conexion, &numero, sizeof(uint32_t), 0);
	return numero;
}