#include "interfaz.h"

// Para recibir los datos de un proceso enviados por el kernel
t_peticion_instruccion* recibir_paquete_proceso_cpu(int fd_conexion) {
    t_peticion_instruccion* proceso = malloc(sizeof(t_peticion_instruccion)); 
    
    uint32_t codOp = EN_ESPERA;
    
    while(codOp != PROCESO_A_EJECUTAR) {
        codOp = recibir_operacion(fd_conexion);
    }

    uint32_t size;
    void *buffer = recibir_buffer(&size, fd_conexion);

    int desplazamiento = 0;
    memcpy(&(proceso->pid), buffer + desplazamiento, sizeof(uint32_t)); //recibo el pid

    desplazamiento += sizeof(uint32_t);
    memcpy(&(proceso->pc), buffer + desplazamiento, sizeof(uint32_t)); //recibo el pc

    free(buffer);

    return proceso; 
}

void enviar_init_proc(int conexion_kernel ,uint32_t pid ,char* archivo,uint32_t tamanio){
    int offset = 0;
    
    uint32_t longitud_archivo = string_length(archivo)+1 ;

    t_buffer* buff = crear_buffer_segun(sizeof(uint32_t)*3 + longitud_archivo);//le saque el +1 porque no lo tiene recibir_proceso_nuevo
    void* inicio = buff->stream;
    aniadir_int_a_buffer(buff,pid,&offset);//agregoo pid|tamanionombrearchivo|nombre|tamaniobytesarchivo
    
    aniadir_string_a_buffer(buff, longitud_archivo,archivo,&offset);
    aniadir_int_a_buffer(buff,tamanio,&offset);

    buff->stream = inicio;

    empaquetar_y_enviar(INIT_PROC,buff,conexion_kernel);

   // liberar_buffer(buff);
}




