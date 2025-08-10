#ifndef RESPUESTAS_A_CPU_H
#define RESPUESTAS_A_CPU_H

#include "../../utils/include/protocolo.h"
#include "manejo_memoria.h"
void retornar_instruccion(int socket_cpu);
void recibir_pedido_instr(int socket_cpu, uint32_t* pid, uint32_t* pc);
void deserializar_pedido_instr(t_buffer* buffer, uint32_t* pid, uint32_t* pc);
void enviar_instruccion(int socket_cpu, char* instruccion);
void retornar_marco_a_mmu(int fd_cpu);
void pedido_escritura_memoria(int cliente_socket);
void pedido_lectura_memoria(int socket_cpu);
uint32_t get_nro_frame(uint32_t direccionFisica);
uint32_t get_offset(uint32_t direccionFisica);
void pedido_devolver_pagina(int socket_cpu);
void pedido_actualizacion_memoria(int socket_cpu);
void pedido_memory_dump(int socket_cpu);
void pedido_swap_out(int socket_cpu);
void pedido_swap_in(int socket_cpu);
#endif