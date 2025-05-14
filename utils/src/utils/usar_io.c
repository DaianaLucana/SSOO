#include "utils/usar_io.h"


//lo va a usar kernel e io
t_buffer* usar_io_serializar(t_usar_io* usar_io){
    t_buffer *buffer = crear_buffer(sizeof(int) * 2 );

    //aniadimos al buffer los datos de usar_io
     aniadir_int_a_buffer(buffer,usar_io->pid);
     aniadir_int_a_buffer(buffer, usar_io->tiempo);

    buffer->stream = stream;//ponerlo en otro lugar

    return buffer;
    //este buffer despues lo vamos a empaquetar
}
//podria haber una funcion de calcular tamanio segun el tipo de operacion este caso usar_io

// esto lo utilizar io cuando recibe el pid y el tiempo de usleep que le manda kernel
t_usar_io *usar_io_deserializar(t_buffer *buffer_usar_io) {
    t_usar_io *usar_io = malloc(sizeof(t_usar_io));

    usar_io->pid = buffer_leer_int(buffer_usar_io);//cambiar nombre
    usar_io->tiempo = buffer_leer_int(buffer_usar_io);
    
    return usar_io;
}

t_usar_io* recibir_usar_io(int conexion){
    t_usar_io* datos;
    //t_paquete* paquete;
    t_buffer* buffer;

    //paquete = recibir_paquete2(conexion);
    buffer = leer_buffer(conexion);
    return usar_io_deserializar(buffer);

}

void comenzar_uso(t_usar_io datos){

	usleep(datos->tiempo);
    log_info(logger, "PID:%d - INICIO DE IO - Tiempo: %d", datos->pid,datos->tiempo);

}

void finalizar_uso(t_usar_io datos,int conexion){

    send(conexion,FINALIZACION_IO,sizeof(enum op_code));

    log_info(logger, "PID:%d - FIN DE IO", datos->pid);

}