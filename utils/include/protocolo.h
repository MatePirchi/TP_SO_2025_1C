#ifndef PROTOCOLO_H_
#define PROTOCOLO_H_

#include <inttypes.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include <commons/bitarray.h>
#include "structures.h"
#include "serializacion.h"

typedef enum {
    
    NUEVA_IO,
    NUEVA_CPU,
    NO_MEMORY,
    GUARDAR_PROCESO,
    OK,
    SOLICITAR_INSTRUCCION,
    RETORNAR_INSTRUCCION,
    EJECUTAR_PROCESO,
    INTERRUPCION,
    BAD_PID,
    WRITE_MEM,
    READ_MEM,
    ESPERA_IO,
    INICIAR_PROC,
    DUMP_MEM,
    EXIT_PROC,
    ENVIAR_PCB,
    PEDIR_MARCO,
    PEDIR_PAGINA,
    ACTUALIZAR_MEM,
    SUSP_PROC, //Quitar de memoria y guardar en swap
    DESUSP_PROC, //Traer de swap a memoria
    END,
} op_code;

typedef struct{
    op_code codigo_operacion; //codigo de operacion
    t_buffer* buffer; //buffer que contiene el payload
}t_paquete;

//////  UN SERIALIZAR Y UN DESERIALIZAR POR CADA MENSAJE   //////
// / / / / / / / / / / / / / / / / / / / / / / / / / / / / / / //
////// Algunos no necesitan enviar nada en el payload,     //////
////// asi que esos no tienen un serializar/deserializar   //////
////// por implementar. Otros comparten el deserializar    //////
////// con algun otro mensaje. Etc.                        //////


////// FORMATO GENERAL //////
/// Serializar
// void* serializar_cosa(...variables);
//          -> si es de longitud variable comienza con size_t* size para conocer el tamanio post-serializar
//              ej.: void* serializar_cadena(size_t* size, char* cadena);
//
/// Deserializar
// void deserializar_cosa(void* stream, ...punteros a variables);
//          -> args de longitud variable llevan a la derecha su tamanio
//              salvo que se pueda determinar el tamanio de otra forma
//              ej.: deserializar_cadena(void* stream, char** cadena, size_t size_cadena);
//
/// Send
// bool send_cosa(int fd, ...variables); -> exito? true : false;
//
/// Recv
// bool recv_cosa(int fd, ...punteros a variables); -> exito? true : false;
//////


//////////// Envio y Recepcion /////////////
// Para enviar un mensaje entre modulos
// 1) creas un buffer "crear_buffer(tamanio_del_payload)"
// 2) serializas el mensaje en el buffer "serializar_mensaje(buffer, ...args)"
// 3) llamas a "crear_paquete_y_enviar(buffer, fd, codigo_operacion)"
//
// Para recibir un mensaje entre modulos
// 1) llamas a "recibir_codigo_op(fd)" y usas el code_op para decidir que hacer con el mensaje
// 2) llamas a "recibir_buffer(fd, buffer)" y guardas el resultado en un buffer
// 3) deserializas el buffer "deserializar_mensaje(buffer, ...args)"
// 4) destruis el buffer "destruir_buffer(buffer)"


//////////// MENSAJES /////////////

bool recv_uint32_t(int fd, uint32_t* num);
void deserializar_uint32_t(void* stream, uint32_t* n);
void* serializar_contenido_archivo(size_t*, char*, t_log*);
op_code recibir_cop(int fd);
void destruir_paquete(t_paquete* paquete);



// Generico
bool recibir_string(int socket_conexion, char** dest);
void enviar_string (char* mensaje, int socket_conexion, op_code codigo_operacion);
bool send_codigo_op(int fd, op_code cop);
void crear_paquete_y_enviar(t_buffer* buffer, int fdconexion, op_code codigo_operacion);
bool recibir_buffer(int fd_conexion, t_buffer** dest);
void enviar_numero(int socket_conexion, uint32_t numero, op_code codigo_operacion);
uint32_t recibir_numero(int socket_conexion);
#endif
