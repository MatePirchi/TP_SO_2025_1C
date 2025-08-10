#include "../include/mmu.h"
int tamanio_pagina_mem;

void cargar_datos_memoria(int tamanio) {
    tamanio_pagina_mem = tamanio;
}

//retorna floor(dirección_lógica / tamaño_página)
int get_nro_pagina(uint32_t direccion_logica) {
    return (int)floor(direccion_logica / tamanio_pagina_mem);
}

int get_desplazamiento(uint32_t direccion_logica){
    return direccion_logica % tamanio_pagina_mem;
}

uint32_t get_direccion_fisica(uint32_t direccion_logica, int pid, int fd_memoria) {
    int marco;
    if(CPU_CFG->ENTRADAS_TLB > 0) {
        if (buscar_en_tlb(get_nro_pagina(direccion_logica), &marco)) {
            log_info(cpu_log, "PID: %d - TLB Hit - Pagina: %d", pid, get_nro_pagina(direccion_logica));
            return (marco * tamanio_pagina_mem) + get_desplazamiento(direccion_logica);
        }
        log_info(cpu_log, "PID: %d - TLB Miss - Pagina: %d", pid, get_nro_pagina(direccion_logica));
    }
    marco = pedir_nro_marco(direccion_logica, pid, fd_memoria);

    if (CPU_CFG->ENTRADAS_TLB > 0) {
        agregar_a_tlb(get_nro_pagina(direccion_logica), marco);
    }
    return (marco * tamanio_pagina_mem) + get_desplazamiento(direccion_logica);
}

uint32_t pedir_nro_marco(uint32_t direccion_logica, int pid, int fd_memoria) {
    t_buffer* buffer = crear_buffer(sizeof(uint32_t) * 2);
    uint32_t nroPag = get_nro_pagina(direccion_logica);
    agregar_uint32_a_buffer(buffer, pid);
    agregar_uint32_a_buffer(buffer, nroPag);
    crear_paquete_y_enviar(buffer, fd_memoria, PEDIR_MARCO);
    destruir_buffer(buffer);
    if(recibir_cop(fd_memoria) != OK){
        log_error(cpu_log, "Error al pedir marco para PID %d y dirección lógica %d", pid, direccion_logica);
        return UINT32_MAX; // Error al pedir marco
    }
    uint32_t nro_marco = recibir_numero(fd_memoria);
    log_info(cpu_log, "PID: %d - OBTENER MARCO - Pagina: %d - Marco: %d", pid, nroPag, nro_marco);
    return nro_marco;
}