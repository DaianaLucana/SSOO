#include<interfaz.h>


int main(int argc, char *argv[])
{
    saludar("kernel");

    t_config *config;
    char * proceso_pseudocodigo = argv[1];
    char * tamanio_proceso_charAsterisco = argv[2];
    uint32_t tamanio_archivo = atoi(tamanio_proceso_charAsterisco);

    colaNew = queue_create();
    colaReady = queue_create();
    colaExec = queue_create();
    pthread_t hiloServidorIO;
    pthread_t hiloServidorCPUDispatch;
    pthread_t hiloServidorCPUInterrupt;
    pthread_t hiloPlanificadorLargoPlazo;
    pthread_t hiloPlanificadorCortoPlazo;
    
    lista_dispositivos_io = list_create ();
    lista_cpus = list_create();

    iniciar_mutex();
    
    logger = iniciar_logger("kernel.log", "KERNEL_LOGGER");

    log_info(logger, "Hola soy un log de kernel que sirve para ver si esta inicializado");

    config = iniciar_config("./kernel.config");

    /* ------- KERNEL COMO CLIENTE ------- */

    char *ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    char *puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");
    char* algoritmo_corto_plazo = config_get_string_value(config, "ALGORITMO_CORTO_PLAZO");




    
    leer_consola();

    //iniciar planificado largo plazoS
    pid = pid + 1;
    
    push_cola_new(crear_pcb(pid,proceso_pseudocodigo,tamanio_archivo));
    datos_para_planificador* datos_planificador = malloc(sizeof(datos_para_planificador)) ; //liberar
    datos_planificador->nombreArchivo = proceso_pseudocodigo;
    datos_planificador->tamanioBytes = tamanio_archivo;
    datos_planificador->algoritmo_largo_plazo = algoritmo_corto_plazo; //los nombres son medios confusos pero en fin se usa fifo
    datos_planificador->pid = pid;
    datos_planificador->ip_memoria = ip_memoria;
    datos_planificador->puerto_memoria = puerto_memoria;

    pthread_create(&hiloPlanificadorLargoPlazo, NULL, (void*)planificador_largo_plazo, (void*)datos_planificador);
    pthread_create(&hiloPlanificadorCortoPlazo, NULL, (void*)planificador_corto_plazo, NULL);

    pthread_detach(hiloPlanificadorLargoPlazo);
    pthread_detach(hiloPlanificadorCortoPlazo);
    
    //agarramos el proceso pasado por consola , lo añadimos a new
    //Si new no tiene otro proceso , incializamos eese proceso
    //le preguntamois a memoria si tiene espacio , si esta OK , lo pasamos a ready .

    //despues de pasarlo a ready viene la plnificacion corto plazo
    // en ella se selecciona el procesoa ejecutar , se agrega a la cola exec
    //y despues se enviará a uno de los módulos CPU (conectados y libres) 

    //recibimos el PID por parte del cpu y vemos si replanificar en caso de que la cpu mande "replanificar"

    
    


    // conexion memoria
    int fd_conexion_memoria = crear_conexion(ip_memoria, puerto_memoria);
    enviar_mensaje("KERNEL",fd_conexion_memoria);
    int codOperacion = recibir_operacion(fd_conexion_memoria);
    if(codOperacion == MENSAJE){
    recibir_mensaje_desde_cliente(fd_conexion_memoria);
    }

    /* ------- KERNEL COMO SERVIDOR ------- */

    // hilo para atender Conexion de IO
    
    
    //creo y reservo memoria para los tipos de datos de cada 
    t_datos_thread_servidor* datosServidorIO = malloc(sizeof(t_datos_thread_servidor));
    t_datos_thread_servidor* datosServidorCPUDispatch = malloc(sizeof(t_datos_thread_servidor));
    t_datos_thread_servidor* datosServidorCPUInterrupt = malloc(sizeof(t_datos_thread_servidor));
    //Le pongo datos a cada uno para pasarlos
    llenarDatosParaThread(datosServidorIO,config,"PUERTO_ESCUCHA_IO","io","ESCUCHA_IO");
    llenarDatosParaThread(datosServidorCPUDispatch,config,"PUERTO_ESCUCHA_DISPATCH","dispatch","DISPATCH(CPU)");
    llenarDatosParaThread(datosServidorCPUInterrupt,config,"PUERTO_ESCUCHA_INTERRUPT","interrupt","INTERRUPT(CPU)");



    pthread_create(&hiloServidorIO, NULL, (void *)atenderConexion_io, (void *)datosServidorIO);
    pthread_create(&hiloServidorCPUDispatch, NULL, (void *)atenderConexion_de_cpu, (void *)datosServidorCPUDispatch);
    pthread_create(&hiloServidorCPUInterrupt, NULL, (void *)atenderConexion_de_cpu, (void *)datosServidorCPUInterrupt);


    pthread_join(hiloServidorIO, NULL);
    pthread_join(hiloServidorCPUDispatch, NULL);
    pthread_join(hiloServidorCPUInterrupt, NULL);

    //Libero memoria de las estructuras
    free(datosServidorIO);
    free(datosServidorCPUDispatch);
    free(datosServidorCPUInterrupt);
    free(datos_planificador);


    /* --------------------------------------*/

    terminar_programa(fd_conexion_memoria, logger, config);

    finalizar_mutex();

    return EXIT_SUCCESS;
}






