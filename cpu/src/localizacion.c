#include <stdio.h>
#include "interfaz.h"

// Esta funcion es similar a la que se encuentra en interfaz.c de kernel
// La unica diferencia es el codigo de operacion
void enviar_solicitud_a_memoria(int conexion,uint32_t pid,uint32_t pc){
	t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)SOLICITUD_INSTRUCCION;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t)*2;

	paquete->buffer->stream = malloc(paquete->buffer->size);

//	op_code | size buffer | pid | pc

    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, &pc, sizeof(uint32_t));
	
	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
}


// Esta etapa solicita la instruccion a memoria y la recibe como cadena de caracteres
char* fetch(int fd_conexion, uint32_t pid, uint32_t pc) {
    uint32_t cadenaSize;
    uint32_t codOp;

    // Envia la solicitud a memoria a traves de un paquete -> Por cada solicitud SIEMPRE SE ENVIA PID Y PC
    enviar_solicitud_a_memoria(fd_conexion, pid, pc);


    // Recibe respuesta de la memoria: una linea de instruccion
    void *buffer = recibir_buffer(&cadenaSize, fd_conexion);
    char* instruccion = malloc(cadenaSize + 1); // +1 para el caracter nulo

    int desplazamiento = 0;
    memcpy(&codOp, buffer, sizeof(uint32_t)); //recibo el codigo de operacion

    if (codOp != SIGUIENTE_INSTRUCCION) {
        log_error(logger, "Se esperaba el codigo de operacion SIGUIENTE_INSTRUCCION, pero se recibio %d", codOp);
        free(buffer);
        return NULL;
    }

    desplazamiento += sizeof(uint32_t);
    memcpy(instruccion, buffer + desplazamiento, cadenaSize); // Se copia la cadena en el espacio asignado por instruccion

    free(buffer);
    return instruccion;
}


