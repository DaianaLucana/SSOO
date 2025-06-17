#ifndef MMU_H
#define MMU_H

#include #include "utils/hello.h"

typedef struct {
    char* entradas_tlb;
    char* reemplazo_tlb;
    char* entradas_cache;
    char* reemplazo_cache;
    char* retardo_cache;
} valores_cache;

void iniciar_mmu(int fd_conexion, valores_cache* configuracion);

#endif