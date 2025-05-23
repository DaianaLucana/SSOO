#include<interfaz.h>


int main(int argc, char *argv[])
{
   saludar("kernel");

    // Validar argumentos
    if (argc < 3) {
        fprintf(stderr, "Uso: %s <archivo_pseudocodigo> <tamanio_proceso>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Obtener argumentos iniciales
    char *proceso_pseudocodigo = argv[1];
    uint32_t tamanio_proceso = atoi(argv[2]);

    // Crear colas y listas
    colaNew = queue_create();
    colaReady = queue_create();
    colaBlocked = queue_create();
    colaSuspReady = queue_create();

    lista_dispositivos_io = list_create();
    lista_cpus = list_create();
    lista_procesos_espera_entrada_salida = list_create();
    listaExec = list_create();
    // Inicializar logger y config
    logger = iniciar_logger("kernel.log", "KERNEL_LOGGER");
    t_config* config = iniciar_config("./kernel.config");

    char* ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");
    char *corto_plazo = config_get_string_value(config, "ALGORITMO_CORTO_PLAZO");
    char *largo_plazo = config_get_string_value(config,"ALGORITMO_INGRESO_A_READY");

    // Inicializar mutex y semáforos
    iniciar_semaforos();

    leer_consola();
    
    // Crear proceso inicial
    uint32_t nuevo_pid = obtener_pid();
    pcb *pcb_inicial = crear_pcb(nuevo_pid,proceso_pseudocodigo,tamanio_proceso);
    push_cola_new(pcb_inicial);
    sem_post(&sem_nuevo_proceso); // avisamos que hay un nuevo proceso

    // Enviar datos a planificador largo plazo
    datos_planificador = malloc(sizeof(datos_para_planificador));
    datos_planificador->algoritmo_largo_plazo = largo_plazo;
    datos_planificador->algoritmo_corto_plazo = corto_plazo;
    datos_planificador->ip_memoria = ip_memoria;
    datos_planificador->puerto_memoria = puerto_memoria;

    // Crear hilos de planificación
    pthread_t hiloPlanificadorLargoPlazo;
    pthread_t hiloPlanificadorCortoPlazo;
    pthread_create(&hiloPlanificadorLargoPlazo, NULL, (void *)planificador_largo_plazo,NULL);
    pthread_create(&hiloPlanificadorCortoPlazo, NULL, (void *)planificador_corto_plazo, NULL);
    pthread_detach(hiloPlanificadorLargoPlazo);
    pthread_detach(hiloPlanificadorCortoPlazo);

    // Conexión con Memoria
    int fd_conexion_memoria = crear_conexion(ip_memoria, puerto_memoria);
    enviar_mensaje("KERNEL", fd_conexion_memoria);
    int codOperacion = recibir_operacion(fd_conexion_memoria);
    if (codOperacion == MENSAJE) {
        recibir_mensaje_desde_cliente(fd_conexion_memoria);
    }

    // Crear hilos para recibir conexiones
    pthread_t hiloServidorIO;
    pthread_t hiloServidorCPUDispatch;
    pthread_t hiloServidorCPUInterrupt;

    t_datos_thread_servidor *datosIO = malloc(sizeof(t_datos_thread_servidor));
    t_datos_thread_servidor *datosDispatch = malloc(sizeof(t_datos_thread_servidor));
    t_datos_thread_servidor *datosInterrupt = malloc(sizeof(t_datos_thread_servidor));

    llenarDatosParaThread(datosIO, config, "PUERTO_ESCUCHA_IO", "io", "ESCUCHA_IO");
    llenarDatosParaThread(datosDispatch, config, "PUERTO_ESCUCHA_DISPATCH", "dispatch", "DISPATCH(CPU)");
    llenarDatosParaThread(datosInterrupt, config, "PUERTO_ESCUCHA_INTERRUPT", "interrupt", "INTERRUPT(CPU)");

    pthread_create(&hiloServidorIO, NULL, (void *)atenderConexion_io, (void *)datosIO);
    pthread_create(&hiloServidorCPUDispatch, NULL, (void *)atenderConexion_de_cpu, (void *)datosDispatch);
    pthread_create(&hiloServidorCPUInterrupt, NULL, (void *)atenderConexion_de_cpu, (void *)datosInterrupt);

    // Esperar hilos de conexión (los otros ya están detached)
    pthread_join(hiloServidorIO, NULL);
    pthread_join(hiloServidorCPUDispatch, NULL);
    pthread_join(hiloServidorCPUInterrupt, NULL);

    // Limpiar recursos
    free(datosIO);
    free(datosDispatch);
    free(datosInterrupt);
    free(datos_planificador);
    terminar_programa(fd_conexion_memoria, logger, config);
    finalizar_semaforos();
  

    return EXIT_SUCCESS;
}






