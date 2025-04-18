#include <utils/hello.h>

void saludar(char* quien) {
    printf("Hola desde %s!!\n", quien);
}



t_config* iniciar_config(char* ruta)
{
	t_config* nuevo_config = config_create(ruta);


	return nuevo_config;
}

t_log* iniciar_logger(char* nombreArchivo,char* nombreProceso)
{
	t_log* nuevo_logger = log_create(nombreArchivo,
									 nombreProceso,
									 0,
									 LOG_LEVEL_INFO);


	return nuevo_logger;
}



int esperar_cliente(int socket_servidor,t_log* logger)
{

	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);
	log_info(logger, "Se conecto un cliente!");

	return socket_cliente;
}