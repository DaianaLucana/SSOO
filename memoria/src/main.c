#include <utils/hello.h>

int main(int argc, char* argv[]) {
    saludar("memoria");

	t_config* config;

    logger = iniciar_logger("memoria.log","MEMORIA_LOGGER");

	log_info(logger, "Hola soy el server de memoria");
    
    config = iniciar_config("./memoria.config");

    //conexion con kernel server de escucha
    char* puertoEscucha = config_get_string_value(config,"PUERTO_ESCUCHA");

	int server_fd = iniciar_servidor(puertoEscucha,"memoria");
	log_info(logger, "Servidor memoria listo para recibir al cliente");

	while (1) {
		pthread_t thread;
		int *fd_conexion_ptr = malloc(sizeof(int));
		*fd_conexion_ptr = esperar_cliente(server_fd);
		datos_cliente_t* datosCliente = malloc(sizeof(datos_cliente_t));
		datosCliente->fd_conexion_ptr=fd_conexion_ptr;
		datosCliente->servidor="MEMORIA";
		// free para fdconexionptr
		pthread_create(&thread,
						NULL,
						(void*) atender_cliente,
						(void*) datosCliente);
		pthread_detach(thread);
	}

	log_destroy(logger);
	config_destroy(config);
	return EXIT_SUCCESS;
}