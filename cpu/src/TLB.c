#include "cache.h"  // implementa

t_tabla_entradas* tlb = NULL;
uint32_t cant_entradas_tlb = 0;
char* algoritmo_reemplazo = NULL;
uint32_t num_pag_solicitado;
uint32_t contador_uso = 0; // Contador global relativo para llevar registro de los accesos a TLB segun LRU

// Auxiliares para LRU

void check_contador_uso() {
    // Verifica que contador_uso no desborde
    if (contador_uso == UINT32_MAX) {
        contador_uso = 0; // Reinicia el contador si llega al máximo

        // Actualiza todos los valores de uso_reciente en la TLB para mantener consistencia
        for (int i = 0; i < list_size(tlb->entradas); i++) {
            t_entrada_tlb* entrada = list_get(tlb->entradas, i);
            entrada->uso_reciente = 0; // Reinicia los valores de uso_reciente
        }
    }
}

void* elegir_mas_antigua(void* entrada1, void* entrada2) {
    t_entrada_tlb* e1 = (t_entrada_tlb*)entrada1;
    t_entrada_tlb* e2 = (t_entrada_tlb*)entrada2;

    // Compara el uso reciente de las dos entradas y devuelve el menor
    return e1->uso_reciente <= e2->uso_reciente ? entrada1 : entrada2; 
}


// Agregar entradas a la TLB dado un algoritmo

agregar_bajo_fifo(t_entrada_tlb* nueva_entrada) {

    if(list_size(tlb->entradas) >= cant_entradas_tlb) {
        // Si la TLB esta llena, se elimina la primera entrada de la lista (la mas antigua)
        t_entrada_tlb* entrada_a_reemplazar = list_remove(tlb->entradas, 0);
        free(entrada_a_reemplazar);
    }
    list_add(tlb->entradas, nueva_entrada);
}

agregar_bajo_lru(t_entrada_tlb* nueva_entrada) {

    nueva_entrada->uso_reciente  = ++contador_uso; // Se asigna el uso más reciente (valor mas alto) a la nueva entrada
    
    if(list_size(tlb->entradas) >= cant_entradas_tlb) {
        // Si la TLB esta llena, se elimina la entrada con el uso mas antiguo (valor más bajo)
        // Se obtiene la que tenga el uso reciente mas bajo
        t_entrada_tlb* entrada_a_reemplazar = list_get_minimum(tlb->entradas, elegir_mas_antigua);
        // Para eliminar el elemento, se usa list_remove_element que devuelve true si lo pudo eliminar.
        if (list_remove_element(tlb->entradas, entrada_a_reemplazar)) free(entrada_a_reemplazar);
    }
    check_contador_uso(); 
    list_add(tlb->entradas, nueva_entrada);
}

void agregar_a_tlb(uint32_t pagina, uint32_t frame) {
    t_entrada_tlb* nuevaEntrada = malloc(sizeof(t_entrada_tlb));
    nuevaEntrada->pagina = pagina;
    nuevaEntrada->frame  = frame;

    if (strcmp(algoritmo_reemplazo, "FIFO") == 0) {
        agregar_bajo_fifo(nuevaEntrada);
    } else if (strcmp(algoritmo_reemplazo, "LRU") == 0) {
        agregar_bajo_lru(nuevaEntrada);
    } else {
        // Implementar otro algoritmo de reemplazo si es necesario
        log_error(logger, "Algoritmo de reemplazo no soportado: %s", algoritmo_reemplazo);
        free(nuevaEntrada);
        return;
    }
}

// Busqueda de paginas

bool pagina_esta_en_tlb(void* entrada) {
    t_entrada_tlb* e = (t_entrada_tlb*)entrada;
    return e->pagina == num_pag_solicitado;
}

t_entrada_tlb* verificar_en_tlb(uint32_t num_pagina) {
    t_entrada_tlb* entrada;
    num_pag_solicitado = num_pagina;

    entrada = list_find(tlb->entradas, pagina_esta_en_tlb);

    if(entrada != NULL && strcmp(algoritmo_reemplazo, "LRU") == 0) {
        // Si se usa LRU, se actualiza el uso reciente de la entrada encontrada
        entrada->uso_reciente = ++contador_uso;  // Se asigna el uso más reciente (valor mas alto)
        check_contador_uso(); 
    }

    return entrada;  // Retorna NULL si no se encuentra la pagina en la TLB
}

// Creacion de TLB

void crear_TLB(int cant_entradas, char* algoritmo) {
    t_tabla_entradas* tabla = malloc(sizeof(t_tabla_entradas));

    tabla->entradas = list_create();

    cant_entradas_tlb = cant_entradas;  // Se guarda la cantidad de entradas de la TLB
    algoritmo_reemplazo = algoritmo;  // Se guarda el algoritmo de reemplazo para la TLB
    tlb = tabla;  // la tabla creada sera la tlb del modulo
}

