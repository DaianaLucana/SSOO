#include <utils/hello.h>
#include "decodificacion.h"

proceso_datos* recibir_paquete_proceso_cpu(int fd_conexion) {
    proceso_datos* proceso = malloc(sizeof(proceso_datos)); //LIBERAR
    uint32_t size;
    uint32_t codOp;

    void *buffer = recibir_buffer(&size, fd_conexion);

    int desplazamiento = 0;
    memcpy(&codOp, buffer, sizeof(uint32_t)); //recibo el codigo de operacion

    if (codOp != PROCESO_A_EJECUTAR) {
        log_error(logger, "Se esperaba el codigo de operacion PROCESO_A_EJECUTAR, pero se recibio %d", codOp);
        free(buffer);
        free(proceso);
        return NULL;
    }

    desplazamiento += sizeof(uint32_t);
    memcpy(&(proceso->pid), buffer + desplazamiento, sizeof(uint32_t)); //recibo el pid

    desplazamiento += sizeof(uint32_t);
    memcpy(&(proceso->pc), buffer + desplazamiento, sizeof(uint32_t)); //recibo el pc

    free(buffer);

    return proceso; 
}


char* decode(char* instruccion) {
    // Aca se interpreta la instruccion a ejecutar 
    // Tambien se realiza la traduccion de direcciones en caso de ser necesario
    // Posteriormente, este modulo sera vinculado con la mmu, la cache y la tlb

    return instruccion;
}
