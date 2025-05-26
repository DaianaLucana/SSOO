#include "ejecucion.h"
#include "mmu.h"

void enviar_solicitud_escritura(int conexion, uint32_t direccion, char* datos){

	t_paquete *paquete = malloc(sizeof(t_paquete));
    uint32_t tam_datos = strlen(datos) + 1; // +1 para el terminador \0

	paquete->codigo_operacion = (uint32_t)PETICION_ESCRITURA;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t)*2 + tam_datos; // +1 para el terminador \0

	paquete->buffer->stream = malloc(paquete->buffer->size);

    //	op_code | size buffer | direccion | size datos | datos

    int desplazamiento = 0;
    memcpy(paquete->buffer->stream , &direccion, sizeof(uint32_t));

    desplazamiento += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + desplazamiento, &tam_datos, sizeof(uint32_t));
	
    desplazamiento += tam_datos;
    memcpy(paquete->buffer->stream + desplazamiento, datos, tam_datos);

	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
}

void enviar_solicitud_lectura(int conexion, uint32_t direccion, uint32_t tamanio){
    
    t_paquete *paquete = malloc(sizeof(t_paquete));

    paquete->codigo_operacion = (uint32_t)PETICION_LECTURA;
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = sizeof(uint32_t)*2; // +1 para el terminador \0

    paquete->buffer->stream = malloc(paquete->buffer->size);

    //	op_code | size buffer | direccion | tamanio

    int desplazamiento = 0;
    memcpy(paquete->buffer->stream , &direccion, sizeof(uint32_t));

    desplazamiento += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + desplazamiento, &tamanio, sizeof(uint32_t));

    enviar_paquete(paquete, conexion);
    eliminar_paquete(paquete);
}


/* Funciones principales */

void ejecutar_write(uint32_t pid, uint32_t direccion, char* datos, int conexion_memoria) {
    uint32_t cadenaSize;
    uint32_t direccionFisica = traducir_a_direccion_fisica(direccion);
    enviar_solicitud_escritura(conexion_memoria, direccionFisica, datos);

    char* respuesta;
    int codOperacion = recibir_operacion(conexion_memoria);
    if (codOperacion == MENSAJE) {
        // Recibe respuesta de la memoria: una linea de instruccion
        respuesta = recibir_buffer(&cadenaSize, conexion_memoria);
    }

    log_info(logger, "PID: %d - Accion: ESCRIBIR - Direccion fisica: %d - valor: VALOR ESCRITO", pid, direccionFisica);
}

void ejecutar_read(uint32_t pid, uint32_t direccion, uint32_t tamanio, int conexion_memoria) {
    uint32_t cadenaSize;
    uint32_t direccionFisica = traducir_a_direccion_fisica(direccion); 
    enviar_solicitud_lectura(conexion_memoria, direccionFisica, tamanio);

    char* respuesta;
    int codOperacion = recibir_operacion(conexion_memoria);
    if (codOperacion == MENSAJE) {
        // Recibe respuesta de la memoria: una linea de instruccion
        respuesta = recibir_buffer(&cadenaSize, conexion_memoria);
    }

    log_info(logger, "PID: %d - Accion: LEER - Direccion fisica: %d - valor: VALOR LEIDO", pid, direccionFisica);
}

void ejecutar_goto(uint32_t valor) {
    
    log_info(logger, "Ejecutando GOTO a valor: %d", valor);
    pc = valor;//pc tiene que ser una variable global 
}

void ejecutar_io(char* dispositivo, uint32_t tiempo) {
    
}

void ejecutar_init_proc(char* archivo, uint32_t tamanio, int conexion_kernel) {
    
    enviar_paquete_proceso_memoria(conexion_kernel,);
}

void ejecutar_dump_memory(){
    
}

void ejecutar_exit() {
    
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
