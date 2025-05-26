#ifndef INTERFAZ_H
#define INTERFAZ_H

#include <utils/hello.h>
#include "utils/usar_io.h"
#include <stdbool.h>

extern uint32_t pid;
extern uint32_t pc;

typedef enum {
    INICIO,
    EN_ESPERA,
    INST_NOOP,
    INST_WRITE,
    INST_READ,
    INST_GOTO,
    INST_IO,
    INST_INIT_PROC,
    INST_DUMP_MEMORY,    
    INST_EXIT,
    PETICION_ESCRITURA,
    PETICION_LECTURA
} t_instruccion;

t_peticion_instruccion* recibir_paquete_proceso_cpu(int fd_conexion);

void enviar_solicitud_a_memoria(int conexion,uint32_t pid,uint32_t pc);

char* fetch(int fd_conexion, uint32_t pid, uint32_t pc);

t_instruccion decode_execute(char* instruccion,int conexion_kernel,uint32_t pid,uint32_t pc);

void enviar_init_proc(int conexion_kernel ,uint32_t pid ,char* archivo,uint32_t tamanio);

#endif
