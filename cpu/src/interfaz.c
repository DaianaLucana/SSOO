#include "interfaz.h"

// Para recibir los datos de un proceso enviados por el kernel
t_peticion_instruccion* recibir_paquete_proceso_cpu(int fd_conexion) {
    t_peticion_instruccion* proceso = malloc(sizeof(t_peticion_instruccion)); 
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






