#include <utils/hello.h>

int main(int argc, char* argv[]) {
    saludar("kernel");
  
	t_config* config;

    logger = iniciar_logger("kernel.log","KERNEL_LOGGER");

	log_info(logger, "Hola soy un log de kernel que sirve para ver si esta inicializado");
    
    config = iniciar_config("./kernel.config");

	/* ------- KERNEL COMO CLIENTE ------- */

    char* ip_memoria = config_get_string_value(config,"IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(config,"PUERTO_MEMORIA");

    //conexion memoria
    int fd_conexion_memoria = crear_conexion(ip_memoria,puerto_memoria);
	
	/* ------- KERNEL COMO SERVIDOR ------- */

	char* puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");
 
    int server_fd = iniciar_servidor(puerto_escucha_io);

    esperar_multiples_conexiones(server_fd);
    

	/* --------------------------------------*/ 

	terminar_programa(fd_conexion_memoria, logger, config);

	return EXIT_SUCCESS;
}

