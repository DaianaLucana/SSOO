#include <stdio.h>
#include "cpu.h"         // importa

// Esta funcion es similar a la que se encuentra en interfaz.c de kernel
// La unica diferencia es el codigo de operacion
void enviar_solicitud_a_memoria(int conexion,uint32_t pid,uint32_t pc){
	t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)PETICION_INSTRUCCION;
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
char* fetch(t_proceso_actual* proceso) {
    uint32_t cadenaSize;
    uint32_t pid         = proceso->pid;                    // Proceso a ejecutar
    uint32_t pc          = proceso->pc;                     // Contador
    int conexion_memoria = proceso->fd_conexion_memoria; // Conexion a memoria

    char* ip_memoria = "127.0.0.1";
    char* puerto_memoria = "8002";

    uint32_t codOp = EN_ESPERA; // Inicializa el codigo de operacion

    // Envia la solicitud a memoria a traves de un paquete -> Por cada solicitud SIEMPRE SE ENVIA PID Y PC
    enviar_solicitud_a_memoria(conexion_memoria, pid, pc);

    while(codOp != LINEA_DE_INSTRUCCION) {
        // Recibe respuesta de la memoria: una linea de instruccion
        codOp = recibir_operacion(conexion_memoria);

        //Reconexion por error
        if(codOp == 0) {
            log_error(logger, "Error de conexion con la memoria. Reconectando...");
            conexion_memoria = crear_conexion(ip_memoria, puerto_memoria);
            enviar_solicitud_a_memoria(conexion_memoria, pid, pc);
        }
    }

    char* instruccion = recibir_buffer(&cadenaSize, conexion_memoria);
    log_info(logger, "## PID: %d - FETCH - Program Counter: %d", pid, pc);

	return instruccion;
}


