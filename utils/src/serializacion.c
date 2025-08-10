#include "../include/serializacion.h"


//*-*-*-*-*-*-Funciones Comunicacion-*-*-*-*-*-*-
//Crea un buffer vacio con offset 0 con un payload de tamaño "tamanio"
t_buffer *crear_buffer(uint32_t tamanio){
	t_buffer *buffer = malloc(sizeof(t_buffer));
	memset(buffer, 0, sizeof(t_buffer)); // Inicializar el buffer a cero
	buffer->size = tamanio;
	buffer->offset = 0;
	buffer->stream = malloc(tamanio);
	memset(buffer->stream, 0, tamanio); // Inicializar el stream a cero
	return buffer;
}

//Libera la memoria asociada al buffer y al stream que contiene
void destruir_buffer(t_buffer* buffer){
	free(buffer->stream);
	free(buffer);
}

//Agrega un valor de tamaño "tamanio" al stream del buffer
void agregar_a_buffer(t_buffer *buffer, void *puntero_a_valor, uint32_t tamanio){
	memcpy(buffer->stream + buffer->offset, puntero_a_valor, tamanio);
	buffer->offset += tamanio;
}

//Copia "tamanio" bytes del stream del buffer al destino
void leer_buffer(t_buffer *buffer, void *dest, uint32_t tamanio){
	memcpy(dest, buffer->stream + buffer->offset, tamanio);
	buffer->offset += tamanio;
}

//Agrega un uint32_t al stream del buffer
void agregar_uint32_a_buffer(t_buffer *buffer, uint32_t valor){
	agregar_a_buffer(buffer, &valor, sizeof(uint32_t));
}

//Copia un uint32 del buffer al destino
void leer_uint32(t_buffer *buffer, uint32_t *dest){
	leer_buffer(buffer, dest, sizeof(uint32_t));
}

//Agrega un uint8_t al stream del buffer
void agregar_uint8_a_buffer(t_buffer *buffer, uint8_t valor){
	agregar_a_buffer(buffer, &valor, sizeof(uint8_t));
}

//Copia un uint8_t del buffer al destino
void leer_uint8(t_buffer *buffer, uint8_t *dest){
	leer_buffer(buffer, dest, sizeof(uint8_t));
}

//Agrega el tamanio de un string (uint32_t) y luego el string en si al stream del buffer
//Hecho para ser leido (deserializado) por la funcion "leer_string"
//!!EL BUFFER DEBE TENER ALOCADO (strlengh(string) + 1 + sizeof(uint32_t)) BYTES DE MEMORIA!!
void agregar_string_a_buffer(t_buffer *buffer, char *string){
	uint32_t tamanio = strlen(string) + 1; //+1 para el \0
	agregar_uint32_a_buffer(buffer, tamanio);
	agregar_a_buffer(buffer, string, tamanio);	
}

//Retorna el tamaño que el string va a ocupar en el buffer (si se usa "agregar_string_a_buffer").
//Retorna strlen(string) + 1 + sizeof(uint32_t) (tamanio del string + fin de linea + tamaño del size del string)
size_t sizeofStringAEnviar(char* string){
	return strlen(string) + 1 + sizeof(uint32_t);
}

//Copia un string del buffer al destino
//Primero lee el tamaño del string(uint32_t), aloca espacio y luego lee el string en si
void leer_string(t_buffer *buffer, char **dest){
	uint32_t tamanio;
	leer_uint32(buffer, &tamanio);
	*dest = malloc(tamanio);
	memset(*dest, 0, tamanio); // Inicializar el string a cero
	leer_buffer(buffer, *dest, tamanio);
}


