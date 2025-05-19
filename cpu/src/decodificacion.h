#ifndef DECODIFICACION_H
#define DECODIFICACION_H

typedef struct { // Esta estructura será de utilidad para comenzar el ciclo de instruccion
    uint32_t pid;
    uint32_t pc;
} proceso_datos;

proceso_datos* recibir_paquete_proceso_cpu(int fd_conexion);

char* decode(char* instruccion);

#endif
