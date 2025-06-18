#ifndef DECODE_H
#define DECODE_H

#include "utils/usar_io.h"
#include "utils/hello.h"
#include <stdbool.h>

// Estructura principal para TLB
typedef struct {
    t_list* entradas;
} t_tabla_entradas;  

typedef struct {
    uint32_t pagina;
    uint32_t frame;
}t_entrada_tlb;

uint32_t traducir_a_direccion_fisica(uint32_t direccion_logica);

t_tabla_entradas* crear_TLB(int cantEntradas, char* algoritmoReemplazo);

#endif
