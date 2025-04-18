#include <utils/hello.h>

int main(int argc, char* argv[]) {
    t_log* logger;
	t_config* config;
    char* ip_kernel,ip_memoria;
    char* puerto_kernel_dis,puerto_kernel_int, puerto_memoria;
    char* log_archivo;
    char* log_proceso;
    char* id_cpu = strdup(argv[1]);

    saludar("cpu");

    sprintf(log_archivo, "cpu%s.log", id_cpu);
    sprintf(log_proceso, "logCPU%s", id_cpu);

    logger = iniciar_logger(log_archivo,log_proceso);

	// log_info("tp0.log","Hola! SOy un log",1,LOG_LEVEL_INFO); ??
	log_info(logger, "Hola soy un log de %s que sirve para ver si esta inicializado",id_cpu);
    
    config = iniciar_config("../cpu.config");
        
    if(config ==NULL){
		log_error(logger,"NO PUDO ABRIRSE EL ARCHIVO");
	    }
    //conexion con KERNEL: OBTENEMOS LOS VALORES DEL CONFIG
    ip_kernel = config_get_string_value(config, "IP_KERNEL");
    puerto_kernel_dis = config_get_string_value(config,"PUERTO_KERNEL_DISPATCH");
    puerto_kernel_int = config_get_string_value(config,"PUERTO_KERNEL_INTERRUPT");
    
    //conexion con KERNEL:CREAMOS LAS CONEXIONES
    //HABRIA QUE MOVER CREAR_CONEXION A EL UTILS PARA NO VOLVER A DEFINIRLO

    int fd_conexion_dispatch = crear_conexion(ip_kernel,puerto_kernel_dis) ;
    int fd_conexion_interrupt = crear_conexion(ip_kernel, puerto_kernel_int);

    //conexion con memoria+SWAP: Obtenemos valores del config
    ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config,"PUERTO_MEMORIA");
    
    //conexion con memoria+SWAP: Creamos las conexiones
    int fd_conexion_swap = crear_conexion(ip_memoria, puerto_memoria);



	log_destroy(logger);
	config_destroy(config);
    free(id_cpu);
    //crear funcion para no repetir codigo
    close(fd_conexion_dispatch);
    close(fd_conexion_interrupt);
    close(fd_conexion_swap);
    return 0;
}


