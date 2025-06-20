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
    uint64_t tiempo_acceso; // Para usarlo con el algoritmo LRU
}t_entrada_tlb;

typedef struct {
    uint32_t pagina;
    void* contenido;
    uint64_t tiempo_acceso; // En caso de necesitarse
}t_entrada_cache;

uint32_t traducir_a_direccion_fisica(uint32_t direccion_logica, uint32_t pid);

// TLB

void crear_TLB(int cantEntradas, char* algoritmo);

t_entrada_tlb* verificar_en_tlb(uint32_t num_pagina);

void agregar_a_tlb(uint32_t pagina, uint32_t frame);

void vaciar_entradas();

void vaciar_tlb();

// Cache de paginas

void crear_cache_paginas(int cantEntradas, char* algoritmo, int retardo, uint32_t tamanioPagina);;

t_entrada_cache* verificar_en_cache(uint32_t direccion);

void ejecutar_write_en_cache(t_entrada_cache* entrada_cache, char* datos);

void ejecutar_read_en_cache(t_entrada_cache* entrada_cache, uint32_t tamanio);

void agregar_a_cache(void* datos);

#endif
