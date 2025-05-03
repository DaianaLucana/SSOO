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
    llenarDatosParaThread(datosServidorIO,config,"PUERTO_ESCUCHA_IO","io","ESCUCHA_IO");
    llenarDatosParaThread(datosServidorCPUDispatch,config,"PUERTO_ESCUCHA_DISPATCH","dispatch","DISPATCH(CPU)");
    llenarDatosParaThread(datosServidorCPUInterrupt,config,"PUERTO_ESCUCHA_INTERRUPT","interrupt","INTERRUPT(CPU)");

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

void llenarDatosParaThread(t_datos_thread_servidor* datos,t_config* config,char* puerto,char* nombreServidor,char* tipoDePuerto)
{
    datos->config = config;
    datos->puerto = puerto;
    datos->nombreServidor = nombreServidor;
    datos->tipoDePuerto = tipoDePuerto;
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



