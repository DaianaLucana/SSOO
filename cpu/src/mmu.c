#include "mmu.h"      // implementa
#include "cache.h"    // importa

uint32_t cantNiveles = 0;
uint32_t cantEntradasTabla = 0;
uint32_t tamanioPagina = 0;

t_tabla_entradas* tlb;

void recibir_datos_memoria(uint32_t* cantNiveles, uint32_t* cantEntradasTabla, uint32_t* tamanioPagina, int conexion) { 

    uint32_t size;
    void* buffer = recibir_buffer(&size, conexion);

    int offset = 0;
    memcpy(cantNiveles, buffer + offset, sizeof(uint32_t));

    offset += sizeof(uint32_t);
    memcpy(cantEntradasTabla, buffer + offset, sizeof(uint32_t));

    offset += sizeof(uint32_t);
    memcpy(tamanioPagina, buffer + offset, sizeof(uint32_t));

    free(buffer);
}


/* Funciones principal para traducciones */
uint32_t traducir_a_direccion_fisica(uint32_t direccion) {
    uint32_t direccionFisica;

    // Datos para acceder a las tablas de paginas

    /*uint32_t num_pagina = floor(direccion / tamanioPagina);


    // if(verificar_en_TLB(num_pagina)) { // implementar
    //     direccionFisica = (uint32_t)obtener_frame(num_pagina);  // Hubo un TLB hit
    //     return direccionFisica;
    // }

    // uint32_t entrada_nivel[cantNiveles];
    // uint32_t idNivel = 1;
    // for(int i = 0; i < cantNiveles; i++) {
    //     entrada_nivel[i] = floor(num_pagina / cantEntradasTabla ^ (cantNiveles - idNivel)) % cantEntradasTabla;
    //     idNivel++;
    // }

    // uint32_t desplazamiento = direccion % tamanioPagina;

    return direccionFisica;*/
    return direccion;
}

/* Funcion de inicio de MMU */

void iniciar_mmu(int conexion_memoria, valores_cache* config) {
    int entradas_tlb      = atoi(config->entradas_tlb);
    char* reemplazo_tlb   = config->reemplazo_tlb;
    int entradas_cache    = atoi(config->entradas_cache);
    char* reemplazo_cache = config->reemplazo_cache;
    int retardo_cache     = atoi(config->retardo_cache);

    uint32_t codOp = EN_ESPERA;

    enviar_mensaje_codigo_operacion("DameDatossss", conexion_memoria, SOLICITUD_DATOS_PAGINAS);

    while(codOp != RESPUESTA_DATOS_PAGINAS) {
        // Recibe respuesta de la memoria: una linea de instruccion
        codOp = recibir_operacion(conexion_memoria);
    }
    // Se obtienen los datos necesarios para las traducciones
    recibir_datos_memoria(&cantNiveles, &cantEntradasTabla, &tamanioPagina, conexion_memoria);

    if(entradas_tlb > 0) {
        tlb = crear_TLB(entradas_tlb, reemplazo_tlb);
    } else {
        tlb = NULL;
    }
    
    // crear_cache_paginas(); // implementar

    

    log_info(logger, "MMU iniciada correctamente.");
}
