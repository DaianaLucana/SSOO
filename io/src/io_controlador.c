#include "io_controlador.h"

t_usar_io* recibir_usar_io(int conexion){
    t_usar_io* datos;
    //t_paquete* paquete;
    t_buffer* buffer;

    //paquete = recibir_paquete2(conexion);
    buffer = leer_buffer(conexion); // por algun motivo no me reconoce la referencia de esta funcion que esta en serializacion.c
    datos = usar_io_deserializar(buffer);
    liberar_buffer(buffer);
    return datos;
}

void comenzar_uso(t_usar_io* datos){

	usleep(datos->tiempo);
    log_info(logger, "PID:%d - INICIO DE IO - Tiempo: %d", datos->pid,datos->tiempo);

}

void finalizar_uso(t_usar_io* datos,int conexion){
    int codigo = FINALIZACION_IO;

    send(conexion,&codigo,sizeof(int),0);

    log_info(logger, "PID:%d - FIN DE IO", datos->pid);

    liberar_usar_io(datos);

}
void desconectar_io(int signal){
    extern int fd_conexion_kernel;
    int codigo =DESCONEXION_IO;
    //avisar a kernel 
    send(fd_conexion_kernel,&codigo,sizeof(int),0);
    close(fd_conexion_kernel);
        
    exit(0);
}