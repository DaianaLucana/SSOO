#include <utils/hello.h>
#include "cpu.h" // implementa

#define TAM_NOMBRE_LOG 20
#define TAM_NOMBRE_PROCESO 20

int main(int argc, char* argv[]) {

    /* VARIABLES */

    //para log y config
    char nombre_log[TAM_NOMBRE_LOG];
    char nombre_proceso[TAM_NOMBRE_PROCESO];
    t_config* config;

    //para conexiones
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

    //Crea y revisa conexiones con kernel

    int fd_conexion_dispatch = crear_conexion(ip_kernel,puerto_kernel_dis); // kernel: recibe procesos e instrucciones
    if (fd_conexion_dispatch == -1) {                                       // Si no se pudo conectar al Kernel Dispatch
        log_error(logger, "No se pudo conectar al Kernel dispatch en %s:%s", ip_kernel, puerto_kernel_dis);
        return EXIT_FAILURE;
    }
    log_info(logger, "Conexión establecida con kernel dispatch en %s:%s", ip_kernel, puerto_kernel_dis);

    int fd_conexion_interrupt = crear_conexion(ip_kernel, puerto_kernel_int); // kernel: recibe interrupciones del kernel
    if (fd_conexion_interrupt == -1) { // Si no se pudo conectar al Kernel Interrupt
        log_error(logger, "No se pudo conectar al kernel interrupt en %s:%s", ip_kernel, puerto_kernel_int);
        return EXIT_FAILURE;
    }
    log_info(logger, "Conexión establecida con kernel interrupt en %s:%s", ip_kernel, puerto_kernel_int);

    int fd_conexion_memoria = crear_conexion(ip_memoria, puerto_memoria); // memoria: recibe direcciones e instrucciones
    if (fd_conexion_memoria == -1) { // Si no se pudo conectar a la memoria
        log_error(logger, "No se pudo conectar a la memoria en %s:%s", ip_memoria, puerto_memoria);
        return EXIT_FAILURE;
    }
    

    /* HANDSHAKE INICIAL */

    // al servidor Kernel -> envia el id de la CPU
    enviar_mensaje_codigo_operacion(id_cpu,fd_conexion_dispatch, CPU);  // dispatch
    enviar_mensaje_codigo_operacion(id_cpu,fd_conexion_interrupt, CPU); // interrupt

    // al servidor Memoria -> envia el id de la CPU
    enviar_mensaje(id_cpu,fd_conexion_memoria);
    recibir_mensaje_desde_memoria(fd_conexion_memoria);


    /* CICLO FETCH-DECODE-EXECUTE-CHECKINTERRUPT */
    // Este ciclo se encarga de recibir los datos del proceso a ejecutar,
    // obtener las instrucciones desde memoria, decodificarlas y ejecutarlas.

    while(1) {
        // Se crea una estructura para guardar y manejar el proceso actual
        t_proceso_actual* proceso = recibir_paquete_proceso_cpu(fd_conexion_dispatch);
        proceso->fd_conexion_kernel  = fd_conexion_dispatch;
        proceso->fd_conexion_memoria = fd_conexion_memoria;

        // Setea la operacion en INICIO antes de correr el ciclo
        t_instruccion operacion = INICIO;
        
        while(operacion != INST_EXIT) {

            operacion = fetch_decode_execute(proceso);
    
            // [Check interrupt] -> Verificar si hay interrupciones
    
            // Por cada ciclo se incrementa el PC
            proceso->pc++; 
        }
        // Informa que se terminaron de ejecutar todas las instrucciones asociadas al proceso
        log_info(logger, "Se ejecutaron todas las instrucciones asociadas al proceso: %d", proceso->pid);

        proceso->pid = 0; // Reinicia pid y pc para la proxima iteracion
        proceso->pc  = 0;
    }
    // Una vez ejecutadas todas las instrucciones, se envía un mensaje de finalización al kernel
    log_info(logger, "La CPU %s ha finalizado su ejecucion", id_cpu);


    /* FINALIZACION DEL CPU */

    close(fd_conexion_dispatch);
    close(fd_conexion_interrupt);
    terminar_programa(fd_conexion_memoria, logger, config);

    return 0;
}


