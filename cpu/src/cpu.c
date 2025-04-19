#include <utils/hello.h>

int main(int argc, char* argv[]) {
    //variables para log
    t_log* logger;
    char nombre_log[20];
    char nombre_proceso[20];
    
    //variables para config
    t_config* config;

    //variables para conexiones
    char* ip_kernel,ip_memoria; //ips
    char* puerto_kernel_dis,puerto_kernel_int, puerto_memoria; //puertos
    char* id_cpu; //id que se recibe por consola

    saludar("cpu");

    // Validar Argumentos de Línea de Comando
    if (argc < 2) { // Si no se proporciona un identificador, no podemos continuar
        fprintf(stderr, "Error: Se requiere un identificador para la CPU.\n");
        fprintf(stderr, "Uso: %s <identificador>\n", argv[0]);
        return EXIT_FAILURE; // Salir indicando un error
    }
    id_cpu = argv[1];

    //Iniciar logger
    snprintf(nombre_log, sizeof(nombre_log), "cpu-%s.log", id_cpu); //mete en "nombre_log" el string "cpu-<id_cpu>.log"
    snprintf(nombre_proceso, sizeof(nombre_log), "LOG-cpu-%s", id_cpu); //mete en "nombre_process" el string
    logger = iniciar_logger(nombre_log, nombre_proceso);
	//Logueando cpu
    log_info(logger, "Hola soy un log de %s que sirve para ver si esta inicializado",id_cpu);
    
    //Iniciar config
    config = iniciar_config("./cpu.config");

    /* NO es necesario lo de abajo, está en "iniciar_config"
    if(config ==NULL){
		log_error(logger,"NO PUDO ABRIRSE EL ARCHIVO");
	    }
    */

    //OBTENEMOS LOS VALORES DEL CONFIG
    //del KERNEL: 
    ip_kernel = config_get_string_value(config, "IP_KERNEL");
    puerto_kernel_dis = config_get_string_value(config,"PUERTO_KERNEL_DISPATCH");
    puerto_kernel_int = config_get_string_value(config,"PUERTO_KERNEL_INTERRUPT");
    //de Memoria+SWAP:
    ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config,"PUERTO_MEMORIA");
    
    /****************modificar: crear_conexion segun cliente o servidor ***************
 ****************CAMBIARIA EL FLAG AI_PASSIVE Y PONER LA IP EN NULL o no**********************/
    //CREAMOS LAS CONEXIONES
    //con KERNEL: recibe procesos e intrucciones
    int fd_conexion_dispatch = crear_conexion(ip_kernel,puerto_kernel_dis); 
    //con KERNEL: recibe interrupciones del kernel
    int fd_conexion_interrupt = crear_conexion(ip_kernel, puerto_kernel_int);
    //con memoria+SWAP:
    int fd_conexion_swap = crear_conexion(ip_memoria, puerto_memoria);


    //ENVIAMOS MENSAJES 
    //al servidor Kernel
    enviar_mensaje(id_cpu,fd_conexion_dispatch);
    enviar_mensaje(id_cpu,fd_conexion_interrupt);
    //al servidor Swap
    enviar_mensaje(id_cpu,fd_conexion_swap);



	
    terminar_programa(fd_conexion_swap,logger,config);
    //modificar para no repetir codigo
    close(fd_conexion_dispatch);
    close(fd_conexion_interrupt);
    
    free(id_cpu);
  

    return 0;
}


