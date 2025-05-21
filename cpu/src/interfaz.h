#ifndef INTERFAZ_H
#define INTERFAZ_H

#include <utils/hello.h>
#include <stdbool.h>

typedef enum {
    SIGUIENTE_INSTRUCCION,
    INST_NOOP,
    INST_WRITE,
    INST_READ,
    INST_GOTO,
    INST_IO,
    INST_INIT_PROC,
    INST_DUMP_MEMORY,    
    INST_EXIT
} t_instruccion;

t_peticion_instruccion* recibir_paquete_proceso_cpu(int fd_conexion);

void enviar_solicitud_a_memoria(int conexion,uint32_t pid,uint32_t pc);

char* fetch(int fd_conexion, uint32_t pid, uint32_t pc);

void decode_execute(char* instruccion);







#endif
