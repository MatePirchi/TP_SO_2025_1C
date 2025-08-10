#include "../include/comunicacion.h"

extern t_log* logger;

#define STR(_) #_

typedef struct {
    int fd;
    char* server_name;
} t_procesar_conexion_args;

static void procesar_conexion(void* void_args) {
    t_procesar_conexion_args* args = (t_procesar_conexion_args*) void_args;
    int cliente_socket = args->fd;
    char* server_name = args->server_name;
    free(args);
    op_code cop;
    while (cliente_socket != -1) {

        if (recv(cliente_socket, &cop, sizeof(op_code), 0) != sizeof(op_code)) {
            log_debug(logger, STR(DISCONNECT!));
            return;
        }
        //Se hace un retardo cada vez que CPU pide hacer algo a memoria
        switch (cop) {
            case NUEVA_CPU:
                log_debug(logger, "Nueva CPU conectada");
                enviar_numero(cliente_socket,memoria.tamanio_frame, OK);
                break;;
            case SOLICITAR_INSTRUCCION:
                log_debug(logger, "Pedido de instruccion recibido");
                usleep(memoria.retardo_memoria*1000); // Simular retardo de memoria
                retornar_instruccion(cliente_socket);
                break;

            case WRITE_MEM:
                log_debug(logger, "Pedido de escritura en memoria recibido");
                usleep(memoria.retardo_memoria*1000); // Simular retardo de memoria
                pedido_escritura_memoria(cliente_socket);
                break; 
            case READ_MEM:
                log_debug(logger, "Pedido de lectura de memoria recibido");
                usleep(memoria.retardo_memoria*1000); // Simular retardo de memoria
                pedido_lectura_memoria(cliente_socket);
                break;

            case ACTUALIZAR_MEM:
                log_debug(logger, "Pedido de actualizar memoria recibido");
                usleep(memoria.retardo_memoria*1000); // Simular retardo de memoria
                pedido_actualizacion_memoria(cliente_socket);
                break;
            case PEDIR_PAGINA:
                log_debug(logger, "Pedido de pagina recibido");
                usleep(memoria.retardo_memoria*1000); // Simular retardo de memoria
                pedido_devolver_pagina(cliente_socket);
                break;
            case PEDIR_MARCO: 
                log_debug(logger, "Pedido de marco recibido");
                usleep(memoria.retardo_memoria*1000); // Simular retardo de memoria
                retornar_marco_a_mmu(cliente_socket);
                break;
            
            //Pedidos de Kernel
            case GUARDAR_PROCESO:
                log_debug(logger, "Pedido de guardar PCB recibido");
                bool err = recibir_proceso(cliente_socket);
                if (!err){
                    log_error(logger, "Error al recibir el PCB");
                    return;
                }
                return;
            case DUMP_MEM:
                log_info(logger, "##Kernel Conectado - FD del socket: %d", cliente_socket);
                log_debug(logger, "Pedido de dump de memoria recibido");
                pedido_memory_dump(cliente_socket);
                send_codigo_op(cliente_socket, OK);
                return;
            case EXIT_PROC:
                log_info(logger, "##Kernel Conectado - FD del socket: %d", cliente_socket);
                log_debug(logger, "Pedido de finalizar proceso recibido");
                finalizar_proceso(recibir_numero(cliente_socket));
                send_codigo_op(cliente_socket, OK);
                return;
            case SUSP_PROC:
                log_info(logger, "##Kernel Conectado - FD del socket: %d", cliente_socket);
                log_debug(logger, "Pedido de swap out recibido");
                usleep(memoria.retardo_swap*1000); // Simular retardo de swap
                pedido_swap_out(cliente_socket);
                break;
            case DESUSP_PROC:
                log_info(logger, "##Kernel Conectado - FD del socket: %d", cliente_socket);
                log_debug(logger, "Pedido de swap in recibido");
                usleep(memoria.retardo_swap*1000); // Simular retardo de swap
                pedido_swap_in(cliente_socket);
                break;
            // Errores
            case -1:
                log_error(logger, "Cliente desconectado de MEM...");
                return;
            default:
                log_error(logger, "Algo anduvo mal en el server de MEM, codigo de operacion: %d", cop);
                return;
        }
    }

    log_warning(logger, "El cliente se desconecto de %s server", server_name);
    return;
}

int server_escuchar(char* server_name, int server_socket) {
    int cliente_socket = esperar_cliente(logger, server_name, server_socket);

    if (cliente_socket != -1) {
        log_debug(logger, "Cliente conectado al %s server", server_name);
        pthread_t hilo;
        t_procesar_conexion_args* args = malloc(sizeof(t_procesar_conexion_args));
        args->fd = cliente_socket;
        args->server_name = server_name;
        pthread_create(&hilo, NULL, (void*) procesar_conexion, (void*) args);
        pthread_detach(hilo);
        return true;
    }
    return false;
}

