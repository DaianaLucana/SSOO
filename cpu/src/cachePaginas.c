#include "cache.h"  // implementa

t_tabla_entradas* cache = NULL;
void* memoria_cache = NULL;

uint32_t cant_entradas_cache = 0;
uint32_t retardo_cache = 0;
uint32_t tamanio_pagina;
uint32_t num_pag_solicitado_cache;
char* algoritmo_reemplazo_cache = NULL;

// Auxiliares para CLOCK y CLOCK-M

bool tiene_bit_ref_cero(t_entrada_cache* entrada) {
    return entrada->bit_referencia == 0;
}

bool tiene_bit_mod_cero(t_entrada_cache* entrada) {
    return entrada->bit_modificado == 0;
}

// Agregar a cache dado un algoritmo

void agregar_bajo_clock(t_entrada_cache* nueva_entrada) {

    if(list_size(cache->entradas) >= cant_entradas_cache) {
        // Si la cache esta llena, se busca una entrada con bit_referencia = 0
        t_list_iterator* iterador = list_iterator_create(cache->entradas);

        while(list_iterator_has_next(iterador)) {
            t_entrada_cache* entrada_actual = (t_entrada_cache*)list_iterator_next(iterador);

            if(tiene_bit_ref_cero(entrada_actual)) {  // Ref = 0 -> Mejor victima

                // Se reemplaza la entrada actual con la nueva entrada
                entrada_actual->pagina = nueva_entrada->pagina;
                ejecutar_write_en_cache(entrada_actual, nueva_entrada->contenido); // Escribir el contenido en la cache
                entrada_actual->bit_referencia = 0; // Reiniciar bit de referencia
                list_iterator_destroy(iterador);    // liberar el iterador
                return;                             // Salir del bucle -> De esta forma sale cuando encuentra la primera entrada con bit_ref = 0
            }

            // Si no tiene bit_ref = 0, se lo setea a 0 y se sigue buscando
            entrada_actual->bit_referencia = 0;
        }
    } else {
        nueva_entrada->bit_referencia = 0;
        list_add(cache->entradas, nueva_entrada); // Agregar la nueva entrada a la cache
    }    
}

void agregar_bajo_clock_modificado(t_entrada_cache* nueva_entrada) {

    if(list_size(cache->entradas) >= cant_entradas_cache) {
        // Si la cache esta llena, se busca una entrada con bit_referencia = 0
        t_list_iterator* iterador = list_iterator_create(cache->entradas);

        while(list_iterator_has_next(iterador)) {
            t_entrada_cache* entrada_actual = (t_entrada_cache*)list_iterator_next(iterador);

            if(tiene_bit_ref_cero(entrada_actual) && tiene_bit_mod_cero(entrada_actual)) {  // Ref = 0 ; Mod = 0 -> Mejor victima
                // Se reemplaza la entrada actual con la nueva entrada
                entrada_actual->pagina = nueva_entrada->pagina;
                ejecutar_write_en_cache(entrada_actual, nueva_entrada->contenido); // Escribir el contenido en la cache
                entrada_actual->bit_referencia = 0; // Reiniciar bit de referencia
                entrada_actual->bit_modificado = 0; // Reiniciar bit de modificado
                list_iterator_destroy(iterador);    // liberar el iterador
                return;                             // Salir del bucle -> De esta forma sale cuando encuentra la primera entrada con bit_ref = 0

            } else if (tiene_bit_ref_cero(entrada_actual) && !tiene_bit_mod_cero(entrada_actual)) { // Ref = 0 ; Mod = 1 -> Se le da una oportunidad
                entrada_actual->bit_modificado = 0; 

            } else if (!tiene_bit_ref_cero(entrada_actual) && tiene_bit_mod_cero(entrada_actual)) { // Ref = 1 ; Mod = 0 -> Se le da una oportunidad
                entrada_actual->bit_referencia = 0; 

            } else { // Ref = 1 ; Mod = 1 -> Peor victima
                entrada_actual->bit_referencia = 0;

            }
        }
    } else {
        nueva_entrada->bit_referencia = 0;
        nueva_entrada->bit_modificado = 0;
        list_add(cache->entradas, nueva_entrada); // Agregar la nueva entrada a la cache
    }    
}

void agregar_a_cache(char* datos, uint32_t pid) {
    t_entrada_cache* nuevaEntrada = malloc(sizeof(t_entrada_cache));
    nuevaEntrada->pagina = num_pag_solicitado_cache; // Revisar misma logica de asignacion en TLB
    nuevaEntrada->contenido = datos; // Asignar el contenido de la pagina

    log_info(logger, "PID: %d - Cache Add - Pagina: %d", pid, nuevaEntrada->pagina);

    if (strcmp(algoritmo_reemplazo_cache, "CLOCK") == 0) {
        agregar_bajo_clock(nuevaEntrada);
    } else if (strcmp(algoritmo_reemplazo_cache, "CLOCK-M") == 0) {
        agregar_bajo_clock_modificado(nuevaEntrada);
    } else {
        // Implementar otro algoritmo de reemplazo si es necesario
        log_error(logger, "Algoritmo de reemplazo no soportado: %s", algoritmo_reemplazo_cache);
        free(nuevaEntrada);
        return;
    }
}

// Busqueda de paginas

bool pagina_esta_en_cache(void* entrada) {
    t_entrada_cache* e = (t_entrada_cache*)entrada;
    return e->pagina == num_pag_solicitado_cache;
}

t_entrada_cache* verificar_en_cache(uint32_t direccion) {
    t_entrada_cache* entrada = NULL;
    num_pag_solicitado_cache = direccion / tamanio_pagina;

    entrada = list_find(cache->entradas, pagina_esta_en_cache);
    
    return entrada; // Retorna NULL si no se encuentra la pagina en la cache
}

// Escribir y leer en cache

void ejecutar_write_en_cache(t_entrada_cache* entrada, char* datos) {
    //Se escribe directamente en la cache
    uint32_t direccion = entrada->pagina * tamanio_pagina; // Calculo la direccion de inicio de la pagina en la cache
    uint32_t tamanio = strlen(datos) + 1; // +1 para incluir el terminador nulo

    if (direccion + tamanio > tamanio_pagina) {
        log_error(logger, "Intento de escritura fuera de los límites de la cache: Dirección %d, Tamaño %d", direccion, tamanio);
        return; // o manejar el error de otra manera
    }

    usleep(retardo_cache * 1000); // Simular retardo
    memcpy(memoria_cache + direccion, datos, tamanio); //escribo en la cache

    // entrada->contenido = memoria_cache + direccion; Actualizar el contenido de la entrada con la direccion en la cache?
    entrada->bit_referencia = 1; // Se marca como referenciado
    entrada->bit_modificado = 1; // Se marca como modificado
}

char* ejecutar_read_en_cache(t_entrada_cache* entrada, uint32_t tamanio) {
    // Se lee directamente de la cache
    uint32_t direccion = entrada->pagina * tamanio_pagina; // Calculo la direccion de inicio de la pagina en la cache

    if (direccion + tamanio > tamanio_pagina) {
        log_error(logger, "Intento de lectura fuera de los límites de la cache: Dirección %d, Tamaño %d", direccion, tamanio);
        return NULL; // o manejar el error de otra manera
    }

    usleep(retardo_cache * 1000); // Simular retardo

    char* datos = malloc(tamanio + 1); // +1 para incluir el terminador nulo
    memcpy(datos, memoria_cache + direccion, tamanio);
    datos[tamanio] = '\0'; // Asegurar que la cadena esté terminada en nulo

    // entrada->contenido = memoria_cache + direccion; Actualizar el contenido de la entrada con la direccion en la cache?
    entrada->bit_referencia = 1; // Se marca como referenciado
    return datos;
}
                                                                              
// Creacion de cache de paginas

void crear_cache_paginas(int cant_entradas, char* algoritmo, int retardo, uint32_t tamanioPag) {
    t_tabla_entradas* tabla = malloc(sizeof(t_tabla_entradas));
    memoria_cache = malloc(cant_entradas * tamanioPag); // Reservar memoria para el contenido de la cache

    tabla->entradas = list_create();

    cant_entradas_cache = cant_entradas;
    algoritmo_reemplazo_cache = algoritmo;
    retardo_cache = retardo;
    tamanio_pagina = tamanioPag;
    cache = tabla;
}

// Limpiar paginas de/y cache

void vaciar_entradas_cache() {

    if (cache != NULL) {
        // actualizar_paginas_en_memoria(); Actualiza las paginas modificadas en memoria antes de liberar la cache
        list_clean_and_destroy_elements(cache->entradas, free);  // Libera las entradas de la TLB
    }
}

void vaciar_cache() {
    if(cache != NULL) {
        list_destroy_and_destroy_elements(cache->entradas, free);  // Libera las entradas de la TLB
        free(cache);  // Libera la estructura de la tabla de entradas
        cache = NULL;  // Resetea el puntero a NULL
    }
}