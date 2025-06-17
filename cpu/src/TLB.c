#include "cache.h"  // implementa

t_tabla_entradas* crear_TLB(int cantEntradas, char* algoritmoReemplazo) {
    t_tabla_entradas* tabla = malloc(sizeof(t_tabla_entradas));

    tabla->entradas = list_create();

    // Se crea la TLB conteniendo paginas y frames
    for(int i = 0; i < cantEntradas; i++) {
        t_entrada_tlb* entrada = malloc(sizeof(t_entrada_tlb));
        entrada->pagina = 0;
        entrada->frame  = 0;
        list_add(tabla->entradas, entrada);
    }

    return tabla;
}

