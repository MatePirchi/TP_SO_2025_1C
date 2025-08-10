#ifndef RECIBIR_PROC_H
#define RECIBIR_PROC_H

#include "../../utils/include/utils.h"
#include "../../utils/include/protocolo.h"
#include "manejo_memoria.h"

bool recibir_proceso(int clienteSocket);
bool cargar_instrucciones_a_memoria(t_tabla_proceso* proceso, char* path_pseudocodigo);





/*
int guardar_proceso (t_proc_memoria* proc);
bool recibir_proceso(int clienteSocket);
bool receive_proc_nuevo(int fd, t_proc_memoria* proc, char** pathPseudoCodigo);
bool leer_archivo_pseudocodigo(t_proc_memoria* proc ,char* path_pseudocodigo);
bool deserializar_proceso_nuevo(t_buffer* buffer, t_proc_memoria* proc, char** pathPseudoCodigo);
*/
#endif