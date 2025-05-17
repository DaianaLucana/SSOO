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
    pthread_t hiloServidorCPUInterrumpt;

    pthread_create(&hiloServidorIO, NULL, (void *)atenderConexionIO, config);
    pthread_create(&hiloServidorCPUDispatch, NULL, (void *)atenderConexionCPUDispatch, config);
    pthread_create(&hiloServidorCPUInterrumpt, NULL, (void *)atenderConexionCPUInterrumpt, config);


    pthread_join(hiloServidorIO, NULL);
    pthread_join(hiloServidorCPUDispatch, NULL);
    pthread_join(hiloServidorCPUInterrumpt, NULL);

    /* --------------------------------------*/
    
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



