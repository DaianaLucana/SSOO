#include "utils/hello.h"

int main(int argc, char* argv[]) {
    saludar("kernel");

 	t_config* config = iniciar_config("../kernel.config");

	char* puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");

    logger = iniciar_logger("kernel.log", "KERNEL_LOG");

    int server_fd = iniciar_servidor(puerto_escucha_io);

    esperar_multiples_conexiones(server_fd);

    return EXIT_SUCCESS;
}