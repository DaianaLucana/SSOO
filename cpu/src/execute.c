#include "cpu.h"         // importa
#include "decode.h"
/* Funciones auxiliares para READ y WRITE */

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
	
    desplazamiento += sizeof(uint32_t);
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

void enviar_syscall_io(int conexion, uint32_t pid, uint32_t pc, char* dispositivo, uint32_t tiempo) {
    //aca ejecutamos la consulta enviamos el mensaje a io
    t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)IO;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t)*4
                            +(strlen(dispositivo) + 1);

	paquete->buffer->stream = malloc(paquete->buffer->size);

//	op_code | size buffer | pid | pc | tiempo | tamanio_nombre_dispositivo | nombre_dispositivo

	uint32_t tamanio_nombre_dispositivo = strlen(dispositivo) + 1;
    
    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream , &pc, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, &tiempo, sizeof(uint32_t));
    offset += sizeof(uint32_t);


    memcpy(paquete->buffer->stream + offset, &tamanio_nombre_dispositivo, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, dispositivo, tamanio_nombre_dispositivo);

	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);

}

void enviar_init_proc(int conexion, uint32_t pid, uint32_t pc, char* archivo, uint32_t tamanio){
    int offset = 0;
    
    uint32_t longitud_archivo = string_length(archivo)+1;

    t_buffer* buff = crear_buffer_segun(sizeof(uint32_t)*3 + longitud_archivo);
    void* inicio = buff->stream;
    aniadir_int_a_buffer(buff, pid, &offset);//agregoo pid|tamanionombrearchivo|nombre|tamaniobytesarchivo
    
    aniadir_string_a_buffer(buff, longitud_archivo, archivo, &offset);
    aniadir_int_a_buffer(buff, tamanio, &offset);

    buff->stream = inicio;

    empaquetar_y_enviar(INIT_PROC, buff, conexion);

   // liberar_buffer(buff);
}

void enviar_dump_memory(int conexion, uint32_t pid, uint32_t pc) {
    t_paquete *paquete = malloc(sizeof(t_paquete));

    paquete->codigo_operacion = (uint32_t)DUMP_MEMORY;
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

void enviar_syscall_exit(int conexion, uint32_t pid, uint32_t pc) {
    t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)EXIT;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t);

	paquete->buffer->stream = malloc(paquete->buffer->size);

//	op_code | size buffer | pid | pc

    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, &pc, sizeof(uint32_t));
	
	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
}


/* Funciones principales */

void ejecutar_write(t_proceso_actual* proceso, uint32_t direccion, char* datos) {
    uint32_t cadenaSize;
    uint32_t pid = proceso->pid;
    int conexion_memoria = proceso->fd_conexion_memoria; // Se obtiene el fd de conexion de memoria

    // Traducir la direccion logica a fisica
    uint32_t direccionFisica = traducir_a_direccion_fisica(direccion);
    enviar_solicitud_escritura(conexion_memoria, direccionFisica, datos);

    uint32_t codOp = EN_ESPERA;
    
    while(codOp != MENSAJE) {
        codOp = recibir_operacion(conexion_memoria);
    }
    char* respuesta = recibir_buffer(&cadenaSize, conexion_memoria);

    free(respuesta); // Liberar el buffer recibido
    log_info(logger, "PID: %d - Accion: ESCRIBIR - Direccion fisica: %d - valor: VALOR ESCRITO", pid, direccionFisica);
}

void ejecutar_read(t_proceso_actual* proceso, uint32_t direccion, uint32_t tamanio) {
    uint32_t cadenaSize;
    uint32_t pid = proceso->pid;
    int conexion_memoria = proceso->fd_conexion_memoria; // Se obtiene el fd de conexion de memoria

    uint32_t direccionFisica = traducir_a_direccion_fisica(direccion); 
    enviar_solicitud_lectura(conexion_memoria, direccionFisica, tamanio);

    char* respuesta;
    uint32_t codOp = EN_ESPERA;
    
    while(codOp != MENSAJE) {
        codOp = recibir_operacion(conexion_memoria);
    }
    respuesta = recibir_buffer(&cadenaSize, conexion_memoria);

    free(respuesta); // Liberar el buffer recibido
    log_info(logger, "PID: %d - Accion: LEER - Direccion fisica: %d - valor: VALOR LEIDO", pid, direccionFisica);
}

void ejecutar_goto(t_proceso_actual* proceso, uint32_t valor) {
    uint32_t pid = proceso->pid;
    //uint32_t pc = proceso->pc;  Obtenemos el pc del proceso actual
    proceso->pc = valor - 1;
    log_info(logger, "%d - Ejecutando GOTO a valor: %d",pid ,valor);
    // *pc = valor-1; //le restamos uno porque al salir del switch se incrementara uno 
}

void ejecutar_io(t_proceso_actual* proceso, char* dispositivo, uint32_t tiempo) {
    uint32_t pid = proceso->pid;
    uint32_t pc = proceso->pc; 
    int conexion_kernel = proceso->fd_conexion_kernel; // Se obtiene el fd de conexion del kernel
    
    enviar_syscall_io(conexion_kernel, pid, pc, dispositivo, tiempo);
    log_info(logger, "Ejecutando IO en dispositivo: %s con tiempo: %d", dispositivo, tiempo);
}

void ejecutar_init_proc(t_proceso_actual* proceso, char* archivo, uint32_t tamanio) {
    uint32_t pid = proceso->pid;
    int conexion_kernel = proceso->fd_conexion_kernel; // Se obtiene el fd de conexion del kernel

    enviar_init_proc(conexion_kernel, pid, archivo, tamanio);
    log_info(logger, "%d - Ejecutando INIT_PROC con archivo: %s y tamaño: %d",pid ,archivo, tamanio);
}

void ejecutar_dump_memory(t_proceso_actual* proceso) {
    uint32_t pid = proceso->pid;
    uint32_t pc = proceso->pc;
    int conexion_kernel = proceso->fd_conexion_kernel; // Se obtiene el fd de conexion del kernel

    enviar_dump_memory(conexion_kernel, pid, pc);
    log_info(logger, "Ejecutando DUMP_MEMORY");
}

void ejecutar_exit(t_proceso_actual* proceso) {
    uint32_t pid = proceso->pid;
    uint32_t pc = proceso->pc;
    int conexion_kernel = proceso->fd_conexion_kernel; // Se obtiene el fd de conexion del kernel

    enviar_syscall_exit(conexion_kernel, pid, pc);
    log_info(logger, "Ejecutando EXIT");
}



// --------------------------------------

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
