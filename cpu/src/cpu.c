#include <utils/hello.h>
#include "interfaz.h"


int main(int argc, char* argv[]) {

    /* VARIABLES */

    //variables para log y config
    char nombre_log[20];
    char nombre_proceso[20];
    t_config* config;

    //variables para conexiones
    char* ip_kernel;
    char* ip_memoria; //ips
    char* puerto_kernel_dis;
    char* puerto_kernel_int; 
    char* puerto_memoria; //puertos
    char* id_cpu; //id que se recibe por consola

    saludar("cpu");

    // Validar Argumentos de Línea de Comando
    if (argc < 2) { // Si no se proporciona un identificador, no podemos continuar
        fprintf(stderr, "Error: Se requiere un identificador para la CPU.\n");
        fprintf(stderr, "Uso: %s <identificador>\n", argv[0]);
        return EXIT_FAILURE; // Salir indicando un error
    }
    id_cpu = argv[1];


    /* INICIAR LOGGER Y CONFIG */

    //Iniciar logger
    snprintf(nombre_log, sizeof(nombre_log), "cpu-%s.log", id_cpu); //mete en "nombre_log" el string "cpu-<id_cpu>.log"
    snprintf(nombre_proceso, sizeof(nombre_log), "LOG-cpu-%s", id_cpu); //mete en "nombre_process" el string
    logger = iniciar_logger(nombre_log, nombre_proceso);
	//Logueando cpu
    log_info(logger, "Hola soy un log de cpu %s que sirve para ver si esta inicializado",id_cpu);
    
    //Iniciar config
    config = iniciar_config("./cpu.config");


    /* OBTENER LOS VALORES DEL CONFIG */

    //del KERNEL: 
    ip_kernel = config_get_string_value(config, "IP_KERNEL");
    puerto_kernel_dis = config_get_string_value(config,"PUERTO_KERNEL_DISPATCH");
    puerto_kernel_int = config_get_string_value(config,"PUERTO_KERNEL_INTERRUPT");

    //de MEMORIA:
    ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config,"PUERTO_MEMORIA");
    

    /* CREAR LAS CONEXIONES */

    int fd_conexion_dispatch = crear_conexion(ip_kernel,puerto_kernel_dis); // kernel: recibe procesos e instrucciones
    int fd_conexion_interrupt = crear_conexion(ip_kernel, puerto_kernel_int); // kernel: recibe interrupciones del kernel
    int fd_conexion_swap = crear_conexion(ip_memoria, puerto_memoria); // memoria: recibe direcciones e instrucciones

    //Revisar conexiones con kernel

    if (fd_conexion_dispatch == -1) { // Si no se pudo conectar al Kernel Dispatch
        log_error(logger, "No se pudo conectar al Kernel dispatch en %s:%s", ip_kernel, puerto_kernel_dis);
        return EXIT_FAILURE;
    }
    log_info(logger, "Conexión establecida con kernel dispatch en %s:%s", ip_kernel, puerto_kernel_dis);

    if (fd_conexion_interrupt == -1) { // Si no se pudo conectar al Kernel Interrupt
        log_error(logger, "No se pudo conectar al kernel interrupt en %s:%s", ip_kernel, puerto_kernel_int);
        return EXIT_FAILURE;
    }
    log_info(logger, "Conexión establecida con kernel interrupt en %s:%s", ip_kernel, puerto_kernel_int);

    if (fd_conexion_swap == -1) { // Si no se pudo conectar a la memoria
        log_error(logger, "No se pudo conectar a la memoria en %s:%s", ip_memoria, puerto_memoria);
        return EXIT_FAILURE;
    }
    
    /* Handshake inicial -> Enviar primero id */

    // al servidor Kernel
    enviar_mensaje_codigo_operacion(id_cpu,fd_conexion_dispatch, CPU);

    enviar_mensaje_codigo_operacion(id_cpu,fd_conexion_interrupt, CPU);

    // al servidor Swap
    enviar_mensaje(id_cpu,fd_conexion_swap);

	int codOp = recibir_operacion(fd_conexion_swap);
    if(codOp == MENSAJE){
        recibir_mensaje_desde_cliente(fd_conexion_swap);
    }

    /* Ciclo de peticion de procesos */

    while(1) {
        // Recibir pid y pc desde el kernel
        t_peticion_instruccion* proceso = recibir_paquete_proceso_cpu(fd_conexion_dispatch);

        /* Ciclo de instruccion */

        uint32_t pid = proceso->pid;        // Proceso a ejecutar
        uint32_t pc = proceso->pc;          // Contador
        t_instruccion operacion = INICIO;   // Setea la operacion en INICIO antes de correr el ciclo
        
        while(operacion != INST_EXIT) {

            // [Fetch] -> Obtener la instrucción desde memoria
            char* instruccion = fetch(fd_conexion_swap, pid, pc);
            if(instruccion == NULL) {
                log_info(logger, "No se encontraron mas instrucciones para procesar");
                break; // Corta si no obtiene mas instrucciones
            }
    
            // [Decode -> Execute] -> Decodificar la instrucción y ejecutarla
            operacion = decode_execute(instruccion,fd_conexion_dispatch,fd_conexion_swap,pid,pc);
    
            // [Check interrupt] -> Verificar si hay interrupciones
            /* if(checkInterrupt(fd_conexion_interrupt)) {
                log_info(logger, "Interrupcion recibida para el PID %d", pid);
                break; // Corta si checkInterrupt devuelve true
                
                // Falta implementar la logica cuando se recibe una interrupcion
            } */
    
            // Por cada ciclo se incrementa el PC
            pc++; 
        }

        // Informa que se terminaron de ejecutar todas las instrucciones asociadas al proceso
        log_info(logger, "Se ejecutaron todas las instrucciones asociadas al proceso: %d", pid);

        pid = 0; // Reinicia pid y pc para la proxima iteracion
        pc = 0;
    }
 
    // Una vez ejecutadas todas las instrucciones, se envía un mensaje de finalización al kernel
    log_info(logger, "La CPU %s ha finalizado su ejecucion", id_cpu);

    /* Termina el programa y liberar recursos */

    close(fd_conexion_dispatch);
    close(fd_conexion_interrupt);
    terminar_programa(fd_conexion_swap,logger,config);

    return 0;
}


