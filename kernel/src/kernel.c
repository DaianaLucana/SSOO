#include "utils/hello.h"

int main(int argc, char* argv[]) {
    saludar("kernel");

 	t_config* config;

    logger = iniciar_logger("kernel.log","logKERNEL");

	log_info(logger, "Hola soy un log de kernel que sirve para ver si esta inicializado");
    
    config = iniciar_config("./kernel.config");
/*
    logger = iniciar_logger("kernel.log", "KERNEL_LOGGER");

    config = iniciar_config("../kernel.config");
*/
	char* puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");
 
    int server_fd = iniciar_servidor(puerto_escucha_io);

    esperar_multiples_conexiones(server_fd);

    return EXIT_SUCCESS;
}

