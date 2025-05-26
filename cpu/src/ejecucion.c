#include "ejecucion.h"

void ejecutar_write(uint32_t direccion, char* datos) {
    
    log_info(logger, "Ejecutando WRITE en dirección: %d con datos: %s", direccion, datos);
}

void ejecutar_read(uint32_t direccion, uint32_t tamanio) {
    
    log_info(logger, "Ejecutando READ en dirección: %d con tamaño: %d", direccion, tamanio);
}

void ejecutar_goto(uint32_t valor) {
    
    log_info(logger, "Ejecutando GOTO a valor: %d", valor);
    // pc = valor;//pc tiene que ser una variable global 
}

void ejecutar_io(char* dispositivo, uint32_t tiempo,uint32_t pid,int dispatch) {
    
    //aca ejecutamos la consulta enviamos el mensaje a io
    t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)IO;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t)*3
                            +(strlen(dispositivo) + 1);

	paquete->buffer->stream = malloc(paquete->buffer->size);
//	op_code | size buffer | pid | tiempo | tamanio_nombre_dispositivo | nombre_dispositiov

	uint32_t tamanio_nombre_dispositivo = strlen(dispositivo) + 1;
    
    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, &tiempo, sizeof(uint32_t));
    offset += sizeof(uint32_t);


   memcpy(paquete->buffer->stream + offset, &tamanio_nombre_dispositivo, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, dispositivo, tamanio_nombre_dispositivo);

	enviar_paquete(paquete, dispatch);
	eliminar_paquete(paquete);

    log_info(logger, "Ejecutando IO en dispositivo: %s con tiempo: %d", dispositivo, tiempo);
}

void ejecutar_init_proc(char* archivo, uint32_t tamanio, int conexion_kernel) {
    
    log_info(logger, "Ejecutando INIT_PROC con archivo: %s y tamaño: %d", archivo, tamanio);
}

void ejecutar_dump_memory(){
    
    log_info(logger, "Ejecutando DUMP_MEMORY");
}

void ejecutar_exit() {
    
    log_info(logger, "Ejecutando EXIT");
}

/* para IO */

// Estructura a utilizar -> enviar_paquete_proceso_memoria o empaquetar_y_enviar

// codop = IO | sizebuffer | pid | tiempo | tamanio_nombre_dispositivo | nombre_dispositivo
// socket_dispatch


/* para INIT_PROC */

// Estructura a utilizar -> enviar_paquete_proceso_memoria o empaquetar_y_enviar

// codOp = INIT_PROC | sizebuffer | pid | tamanio_archivo | tamanio_nombre_archivo | nombre_archivo
// socket_dispatch


/* para EXIT */

// Estructura a utilizar -> enviar_mensaje

// codOp = EXIT | sizebuffer | pid 
