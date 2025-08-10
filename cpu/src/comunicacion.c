#include "../include/comunicacion.h"

void recibir_pc_y_pid(int socket_dispatch){
    t_buffer* buffer = NULL;
    if(!recibir_buffer(socket_dispatch, &buffer)){
        log_error(cpu_log, "Error al recibir el buffer con el PID y PC");
        return;
    }
    uint32_t aux;
    leer_uint32(buffer, &aux);
    pid = aux;
    leer_uint32(buffer, &aux);
    pc = aux;
    log_debug(cpu_log, "Recibido PID: %d, PC: %d", pid, pc);
    destruir_buffer(buffer);
}

void atender_kernel_dispatch(int socket_kernel) {
    log_debug(cpu_log, "Atendiendo conexiones de dispatch en el socket: %d", socket_kernel);
    while(socket_kernel >= 0) {
        op_code cop = recibir_cop(socket_kernel);
        if (cop == EJECUTAR_PROCESO) {
            recibir_pc_y_pid(socket_kernel);
            send_codigo_op(socket_kernel, OK); // Responder OK al kernel
            log_debug(cpu_log, "Recibido EJECUTAR_PROCESO para PID: %d, PC: %d", pid, pc);
            ejecutar_ciclo_de_instrucciones(socket_kernel);
            cop = -1;
        }
        else if (cop == -1){
            log_debug(cpu_log, "DESCONEXION DE DISPATCH!");
            exit(EXIT_FAILURE); // Salir del ciclo si hay desconexión
        }
        else {
            log_error(cpu_log, "Código desconocido por dispatch: %d, en socket %d", cop, socket_kernel);
            cop = -1;
        }
    }
}

void escuchar_interrupt(int socket_interrupt) {
    sem_init(&smfInterrpt, 0, 0); // Inicializar semáforo para manejar interrupciones
    while(1) {
        op_code cop = -1;
        cop = recibir_cop(socket_interrupt);
        if (cop == INTERRUPCION) {
            t_buffer* buffer = NULL;
            recibir_buffer(socket_interrupt, &buffer);
            if (buffer == NULL) {
                log_error(cpu_log, "Error al recibir el buffer de interrupción");
                continue; // Volver a intentar recibir
            }

            uint32_t intrrpt_pid;
            leer_uint32(buffer, &intrrpt_pid);
            if (intrrpt_pid != pid){
                log_warning(cpu_log, "PID de interrupción no coincide con el PID actual");
                send_codigo_op(socket_interrupt, BAD_PID);
            }
            else if (sem_trywait(&smfInterrpt) == 0) {
                log_debug(cpu_log, "Ya hay una interrupción pendiente, ignorando la nueva");
                send_codigo_op(socket_interrupt, OK); // Responder OK para no bloquear al kernel
                sem_post(&smfInterrpt); // Retornar el semáforo a 1
            } else {
                if (mot_des != NULL) {
                    free(mot_des);
                    mot_des = NULL;
                }
                leer_string(buffer, &mot_des);
                log_info(cpu_log, "## Llega interrupcion al puerto Interrupt");
                log_debug(cpu_log, "Recibida interrupción para PID: %d con motivo: %s", intrrpt_pid, mot_des);
                sem_post(&smfInterrpt); // se pone el Semaforo en 1
            }
            destruir_buffer(buffer);
        } 
        else if (cop == -1) {
            log_debug(cpu_log, "DESCONEXION DE INTERRUPT!");
            exit(EXIT_FAILURE); // Salir del ciclo si hay desconexión
        }
        else {
            log_error(cpu_log, "Error en la recepción de la instrucción de interrupción en socket %d", socket_interrupt);
            sleep(1); // Esperar un segundo antes de intentar nuevamente
        }
    }
}
