#include <utils/hello.h>

void atenderConexionIO(t_config *config);
void atenderConexionCPUDispatch(t_config *config);
void atenderConexionCPUInterrumpt(t_config *config);


int main(int argc, char *argv[])
{
    saludar("kernel");

    t_config *config;

    logger = iniciar_logger("kernel.log", "KERNEL_LOGGER");

    log_info(logger, "Hola soy un log de kernel que sirve para ver si esta inicializado");

    config = iniciar_config("./kernel.config");

    /* ------- KERNEL COMO CLIENTE ------- */

    char *ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    char *puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");

    // conexion memoria
    int fd_conexion_memoria = crear_conexion(ip_memoria, puerto_memoria);
    enviar_mensaje("KERNEL",fd_conexion_memoria);
    int codOperacion = recibir_operacion(fd_conexion_memoria);
    if(codOperacion == MENSAJE){
    recibir_mensaje_desde_cliente(fd_conexion_memoria);
    }

    /* ------- KERNEL COMO SERVIDOR ------- */

    // hilo para atender Conexion de IO

    pthread_t hiloServidorIO;
    pthread_t hiloServidorCPUDispatch;
    pthread_t hiloServidorCPUInterrupt;
    
    //creo y reservo memoria para los tipos de datos de cada 
    t_datos_thread_servidor* datosServidorIO = malloc(sizeof(t_datos_thread_servidor));
    t_datos_thread_servidor* datosServidorCPUDispatch = malloc(sizeof(t_datos_thread_servidor));
    t_datos_thread_servidor* datosServidorCPUInterrupt = malloc(sizeof(t_datos_thread_servidor));

    //Le pongo datos a cada uno para pasarlos
    datosServidorCPUInterrupt->config = datosServidorCPUDispatch->config = datosServidorIO->config = config;
    //Todos usan el mismo config
    datosServidorIO->puerto = "PUERTO_ESCUCHA_IO";
    datosServidorIO->nombreServidor = "io";
    datosServidorIO->tipoDePuerto = "ESCUCHA_IO";
    datosServidorCPUDispatch->puerto = "PUERTO_ESCUCHA_DISPATCH";
    datosServidorCPUDispatch->nombreServidor = "dispatch";
    datosServidorCPUDispatch->tipoDePuerto = "DISPATCH(CPU)";
    datosServidorCPUInterrupt->puerto = "PUERTO_ESCUCHA_INTERRUPT";
    datosServidorCPUInterrupt->nombreServidor = "interrupt";
    datosServidorCPUInterrupt->tipoDePuerto = "INTERRUPT(CPU)";

    pthread_create(&hiloServidorIO, NULL, (void *)atenderConexion, (void *)datosServidorIO);
    pthread_create(&hiloServidorCPUDispatch, NULL, (void *)atenderConexion, (void *)datosServidorCPUDispatch);
    pthread_create(&hiloServidorCPUInterrupt, NULL, (void *)atenderConexion, (void *)datosServidorCPUInterrupt);

    pthread_join(hiloServidorIO, NULL);
    pthread_join(hiloServidorCPUDispatch, NULL);
    pthread_join(hiloServidorCPUInterrupt, NULL);

    //Libero memoria de las estructuras
    free(datosServidorIO);
    free(datosServidorCPUDispatch);
    free(datosServidorCPUInterrupt);

    /* --------------------------------------*/

    terminar_programa(fd_conexion_memoria, logger, config);

    return EXIT_SUCCESS;
}

void atenderConexion(void* datosServidorSinTipo)
{
    t_datos_thread_servidor* datosServidor = (t_datos_thread_servidor *)datosServidorSinTipo; // Cast a t_datos_thread_servidor
    t_config *config = datosServidor->config;
    char *puerto = datosServidor->puerto;
    char *nombreServidor = datosServidor->nombreServidor;
    char *tipoDePuerto = datosServidor->tipoDePuerto; // "ESCUCHA_IO", "DISPATCH(CPU)", "INTERRUPT(CPU)"

    char *puerto_escucha = config_get_string_value(config, puerto);
    int server_fd = iniciar_servidor(puerto_escucha, nombreServidor);
    esperar_multiples_conexiones(server_fd, tipoDePuerto);
}

    /* ------- KERNEL COMO SERVIDOR ------- */
/*
    // hilo para atender Conexion de IO

    pthread_t hiloServidorIO;
    pthread_t hiloServidorCPUDispatch;
    pthread_t hiloServidorCPUInterrumpt;

    pthread_create(&hiloServidorIO, NULL, (void *)atenderConexionIO, config);
    pthread_create(&hiloServidorCPUDispatch, NULL, (void *)atenderConexionCPUDispatch, config);
    pthread_create(&hiloServidorCPUInterrumpt, NULL, (void *)atenderConexionCPUInterrumpt, config);


    pthread_join(hiloServidorIO, NULL);
    pthread_join(hiloServidorCPUDispatch, NULL);
    pthread_join(hiloServidorCPUInterrumpt, NULL);

    // --------------------------------------

    terminar_programa(fd_conexion_memoria, logger, config);

    return EXIT_SUCCESS;
}


void atenderConexionIO(t_config *config)
{
    
    char *puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");

    int server_fd = iniciar_servidor(puerto_escucha_io,"io");

    esperar_multiples_conexiones(server_fd,"ESCUCHA_IO");
}

void atenderConexionCPUDispatch(t_config *config)
{

    char *puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");

    int server_fd = iniciar_servidor(puerto_escucha_io,"dispatch");

    esperar_multiples_conexiones(server_fd,"DISPATCH(CPU)");
}

void atenderConexionCPUInterrumpt(t_config *config)
{

    char *puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");

    int server_fd = iniciar_servidor(puerto_escucha_interrupt,"interrupt");

    esperar_multiples_conexiones(server_fd,"INTERRUPT(CPU)");
}
*/


