#ifndef MMU_H
#define MMU_H

#include "utils/hello.h"

typedef struct {
    char* entradas_tlb;
    char* reemplazo_tlb;
    char* entradas_cache;
    char* reemplazo_cache;
    char* retardo_cache;
} valores_cache;

typedef enum {
    ELIMINAR_ENTRADAS,
    ELIMINAR_TLB
} t_operacion_eliminar;

void iniciar_mmu(int fd_conexion, valores_cache* configuracion);

void eliminar_paginas_en_tlb(t_operacion_eliminar codOp);

#endif