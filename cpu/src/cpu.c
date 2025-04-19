#include <utils/hello.h>

int main(int argc, char* argv[]) {
    t_log* logger;
	t_config* config;

    char* ip_kernel;
    char* ip_memoria;
    char* puerto_kernel_dis;
    char* puerto_kernel_int;
    char* puerto_memoria;
    char* id_cpu = argv[1];

    saludar("cpu");

    logger = iniciar_logger("cpu.log", id_cpu);
	log_info(logger, "Hola soy un log de %s que sirve para ver si esta inicializado",id_cpu);
    
    
    config = iniciar_config("./cpu.config");
        
    if(config ==NULL){
		log_error(logger,"NO PUDO ABRIRSE EL ARCHIVO");
	    }

    //conexion con KERNEL: OBTENEMOS LOS VALORES DEL CONFIG
    ip_kernel = config_get_string_value(config, "IP_KERNEL");
    puerto_kernel_dis = config_get_string_value(config,"PUERTO_KERNEL_DISPATCH");
    puerto_kernel_int = config_get_string_value(config,"PUERTO_KERNEL_INTERRUPT");
    
    //conexion con KERNEL:CREAMOS LAS CONEXIONES

    //recibe procesos e intrucciones
    int fd_conexion_dispatch = crear_conexion(ip_kernel,puerto_kernel_dis) ;
    //recibe interrupciones del kernel
    int fd_conexion_interrupt = crear_conexion(ip_kernel, puerto_kernel_int);

    //conexion con memoria+SWAP: Obtenemos valores del config
    ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config,"PUERTO_MEMORIA");
    
    //conexion con memoria+SWAP: Creamos las conexiones
    int fd_conexion_swap = crear_conexion(ip_memoria, puerto_memoria);

    //Enviamos  mensajes al servidor Kernel
    enviar_mensaje(id_cpu,fd_conexion_dispatch);
    enviar_mensaje(id_cpu,fd_conexion_interrupt);

    enviar_mensaje(id_cpu,fd_conexion_swap);



	
    terminar_programa(fd_conexion_swap,logger,config);
    //modificar para no repetir codigo
    close(fd_conexion_dispatch);
    close(fd_conexion_interrupt);
    
    free(id_cpu);
  
}


