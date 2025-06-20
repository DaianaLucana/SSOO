#include "cache.h"  // implementa

t_tabla_entradas* cache = NULL;
void* memoria_cache = NULL;

uint32_t cant_entradas_cache = 0;
uint32_t retardo_cache = 0;
uint32_t tamanio_pagina;
uint32_t num_pag_solicitado;
char* algoritmo_reemplazo = NULL;


// Agregar a cache dado un algoritmo



void agregar_a_cache(void* datos) {
    t_entrada_cache* nuevaEntrada = malloc(sizeof(t_entrada_cache));
    nuevaEntrada->pagina = num_pag_solicitado; // Revisar misma logica de asignacion en TLB
    nuevaEntrada->contenido = datos; // Asignar el contenido de la pagina

    if (strcmp(algoritmo_reemplazo, "CLOCK") == 0) {
        agregar_bajo_clock(nuevaEntrada);
    } else if (strcmp(algoritmo_reemplazo, "CLOCK-M") == 0) {
        agregar_bajo_clock_m(nuevaEntrada);
    } else {
        // Implementar otro algoritmo de reemplazo si es necesario
        log_error(logger, "Algoritmo de reemplazo no soportado: %s", algoritmo_reemplazo);
        free(nuevaEntrada);
        return;
    }
}

// Busqueda de paginas

bool pagina_esta_en_cache(void* entrada) {
    t_entrada_cache* e = (t_entrada_cache*)entrada;
    return e->pagina == num_pag_solicitado;
}

t_entrada_cache* verificar_en_cache(uint32_t direccion) {
    t_entrada_cache* entrada;
    num_pag_solicitado = direccion / tamanio_pagina;

    entrada = list_find(cache->entradas, pagina_esta_en_cache);

    return entrada; // Retorna NULL si no se encuentra la pagina en la cache
}
                                                                              
// Creacion de cache de paginas

void crear_cache_paginas(int cant_entradas, char* algoritmo, int retardo, uint32_t tamanioPag) {
    t_tabla_entradas* tabla = malloc(sizeof(t_tabla_entradas));
    memoria_cache = malloc(cant_entradas * tamanioPag); // Reservar memoria para el contenido de la cache

    tabla->entradas = list_create();

    cant_entradas_cache = cant_entradas;
    algoritmo_reemplazo = algoritmo;
    retardo_cache = retardo;
    tamanio_pagina = tamanioPag;
    cache = tabla;
}
