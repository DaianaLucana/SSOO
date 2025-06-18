#include "cache.h"  // implementa

t_tabla_entradas* tlb = NULL;
uint32_t num_pag_solicitado;

// Busqueda de paginas

bool pagina_esta_en_tlb(void* entrada) {
    t_entrada_tlb* e = (t_entrada_tlb*)entrada;
    return e->pagina == num_pag_solicitado;
}

t_entrada_tlb* verificar_en_tlb(uint32_t num_pagina) {
    t_entrada_tlb* entrada;
    num_pag_solicitado = num_pagina;

    entrada = list_find(tlb->entradas, pagina_esta_en_tlb);

    return entrada;  // Retorna NULL si no se encuentra la pagina en la TLB
}

// Creacion de TLB

void crear_TLB(int cant_entradas) {
    t_tabla_entradas* tabla = malloc(sizeof(t_tabla_entradas));

    tabla->entradas = list_create();

    // Se crea la TLB conteniendo paginas y frames
    for(int i = 0; i < cant_entradas; i++) {
        t_entrada_tlb* entrada = malloc(sizeof(t_entrada_tlb));
        entrada->pagina = 0;
        entrada->frame  = 0;
        list_add(tabla->entradas, entrada);
    }

    tlb = tabla;  // la tabla creada sera la tlb del modulo
}

