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

void ejecutar_goto(uint32_t valor,uint32_t* pc,uint32_t pid) {
    
    log_info(logger, "%d - Ejecutando GOTO a valor: %d",pid ,valor);
    // *pc = valor-1; //le restamos uno porque al salir del switch se incrementara uno 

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

void ejecutar_init_proc(char* archivo, uint32_t tamanio, int conexion_kernel,uint32_t pid) {

    log_info(logger, "%d - Ejecutando INIT_PROC con archivo: %s y tamaño: %d",pid ,archivo, tamanio);
    // enviar_init_proc(conexion_kernel ,pid ,archivo,tamanio);

    //enviar_paquete_proceso_memoria(conexion_kernel,);
}

void ejecutar_dump_memory(){
    
}

void ejecutar_exit(int dispatch,uint32_t pid) {
     t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)EXIT;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t);

	paquete->buffer->stream = malloc(paquete->buffer->size);

//	op_code | size buffer | pid | pc

    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);
	
	enviar_paquete(paquete, dispatch);
	eliminar_paquete(paquete);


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
