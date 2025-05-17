#include "utils/usar_io.h"


//lo va a usar kernel e io
t_buffer* usar_io_serializar(t_usar_io* usar_io){
    t_buffer *buffer = crear_buffer_segun(sizeof(int) * 2 );
    void* inicio = buffer->stream;
    //aniadimos al buffer los datos de usar_io
     aniadir_int_a_buffer(buffer,usar_io->pid);
     aniadir_int_a_buffer(buffer, usar_io->tiempo);

    buffer->stream = inicio;//ponerlo en otro lugar

    return buffer;
    //este buffer despues lo vamos a empaquetar y tambien debemos liberarlo
}

//podria haber una funcion de calcular tamanio segun el tipo de operacion este caso usar_io

// esto lo utilizar io cuando recibe el pid y el tiempo de usleep que le manda kernel
t_usar_io* usar_io_deserializar(t_buffer* buffer_usar_io) {
    t_usar_io* usar_io = malloc(sizeof(t_usar_io));

    usar_io->pid = buffer_leer_int(buffer_usar_io);//cambiar nombre
    usar_io->tiempo = buffer_leer_int(buffer_usar_io);
    
    return usar_io;
}
//tambien en el TAD se pondran las funciones de liberar memoria
void liberar_usar_io(t_usar_io* datos){
    if(datos!=NULL){
        free(datos);
    }
}