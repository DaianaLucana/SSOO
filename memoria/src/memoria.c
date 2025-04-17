#include <utils/hello.h>

t_log* logger;

void* atender_cliente(int* fd_conexion_ptr);


int main(int argc, char* argv[]) {

    saludar("memoria");


	t_config* config;


    logger = iniciar_logger("memoria.log","logMEMORIA");


	// log_info("tp0.log","Hola! SOy un log",1,LOG_LEVEL_INFO);
	log_info(logger, "Hola soy el server de memoria");
    
    config = iniciar_config("/home/utnso/TrabajoPractico/tp-2025-1c-Grupo-Piratas-Del-Kernel/memoria/memoria.config");

    //conexion con kernel server de escucha
    char* puertoEscucha = config_get_string_value(config,"PUERTO_ESCUCHA");

	int server_fd = iniciar_servidor(puertoEscucha);
	log_info(logger, "Servidor memoria listo para recibir al cliente");


while (1) {
     pthread_t thread;
     int *fd_conexion_ptr = malloc(sizeof(int));
     *fd_conexion_ptr = esperar_cliente(server_fd);
     pthread_create(&thread,
                    NULL,
                    (void*) atender_cliente,
                    fd_conexion_ptr);
     pthread_detach(thread);
}



log_destroy(logger);
config_destroy(config);
return EXIT_SUCCESS;

}


int esperar_cliente(int socket_servidor)
{

	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);
	log_info(logger, "Se conecto un cliente!");

	return socket_cliente;
}

int iniciar_servidor(char* puerto)
{

	int socket_servidor,err;

	struct addrinfo hints, *servinfo, *p;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, puerto, &hints, &servinfo);

	// Creamos el socket de escucha del servidor
	socket_servidor = socket(servinfo->ai_family,
							servinfo->ai_socktype,
							servinfo->ai_protocol);
	// Asociamos el socket a un puerto
	err = bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
	err = listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_info(logger ,"Listo para escuchar a mi cliente");

	return socket_servidor;
}


int recibir_operacion(int socket_cliente)
{
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}


void* atender_cliente(int* fd_conexion_ptr){
	t_list* lista;
	while (1) {
		int cod_op = recibir_operacion(fd_conexion_ptr);
		switch (cod_op) {
		case MENSAJE:
			// recibir_mensaje(cliente_fd);
			break;
		// case PAQUETE:
		// 	lista = recibir_paquete(cliente_fd);
		// 	log_info(logger, "Me llegaron los siguientes valores:\n");
		// 	list_iterate(lista, (void*) iterator);
			// break;
		case -1:
			log_info(logger, "el cliente se desconecto.");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}

	return EXIT_SUCCESS;
}