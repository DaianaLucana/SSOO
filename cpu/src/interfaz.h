#ifndef INTERFAZ_H
#define INTERFAZ_H

#include <utils/hello.h>
#include <stdbool.h>

// Esta estructura será de utilidad para comenzar el ciclo de instruccion
typedef struct { 
    uint32_t pid;
    uint32_t pc;
} t_peticion_instruccion;

typedef enum {
    SOLICITUD_INSTRUCCION,
    SIGUIENTE_INSTRUCCION,
    NOOP,
    WRITE,
    READ,
    GOTO,
    IO,
    INIT_PROC,
    DUMP_MEMORY,    
    EXIT
} t_instruccion;

t_peticion_instruccion* recibir_paquete_proceso_cpu(int fd_conexion);

void enviar_solicitud_a_memoria(int conexion,uint32_t pid,uint32_t pc);

char* fetch(int fd_conexion, uint32_t pid, uint32_t pc);

void decode_execute(char* instruccion);







#endif
