#ifndef UTILS_COMMS_H_
#define UTILS_COMMS_H_

#include<stdlib.h>
#include<stdio.h>
#include<signal.h>
#include<unistd.h>
#include<sys/socket.h>
#include<netdb.h>
#include<string.h>
#include<commons/string.h>
#include<commons/log.h>
#include<commons/collections/list.h>
#include<commons/error.h>
#include<assert.h>
#include<commons/config.h>
#include<readline/readline.h>
#include<pthread.h>

#include "structures.h"
/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/
typedef struct{
    uint32_t size;//tamaño del payload
    uint32_t offset; //desplazamiento dentro del payload
    void* stream; // payload
}t_buffer;

void leer_string(t_buffer *buffer, char **dest);
void leer_buffer(t_buffer *buffer, void *dest, uint32_t tamanio);
void leer_uint32(t_buffer *buffer, uint32_t *dest);
void agregar_string_a_buffer(t_buffer *buffer, char *string);
void agregar_uint32_a_buffer(t_buffer *buffer, uint32_t valor);
void agregar_a_buffer(t_buffer *buffer, void *puntero_a_valor, uint32_t tamanio);
void destruir_buffer(t_buffer* buffer);
t_buffer *crear_buffer(uint32_t tamanio);
size_t sizeofStringAEnviar(char* string);


#endif
