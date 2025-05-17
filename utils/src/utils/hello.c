#include <utils/hello.h>


void saludar(char *quien)
{
	printf("Hola desde %s!!\n", quien);
}

t_log *logger;

int iniciar_servidor(char *puerto, char *nombreServidor)
{
	int socket_servidor;
	struct addrinfo hints;
	struct addrinfo *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, puerto, &hints, &servinfo);

	// Creo el socket de escucha del servidor
	socket_servidor = socket(servinfo->ai_family,
							 servinfo->ai_socktype,
							 servinfo->ai_protocol);

	// Asociamos el socket a un puerto
	bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
	listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_trace(logger, "Listo para escuchar a mi cliente");
	log_info(logger, "Servidor %s listo para recibir clientes...", nombreServidor);

	return socket_servidor;
}

t_log *iniciar_logger(char *nombreArchivo, char *nombreProceso)
{

	t_log *nuevo_logger = log_create(nombreArchivo, nombreProceso, 0, LOG_LEVEL_INFO);

	if (nuevo_logger == NULL)
	{
		perror("Se produjo un error");
		exit(EXIT_FAILURE);
	}

	// log_info(logger, "Logger iniciado correctamente");
	return nuevo_logger;
}

t_config *iniciar_config(char *ruta)
{

	t_config *nuevo_config = config_create(ruta);

	if (nuevo_config == NULL)
	{
		perror("No se encontró el archivo en el path especificado");
		exit(EXIT_FAILURE);
	}
	// log_info(logger, "Config iniciado correctamente");

	return nuevo_config;
}

int esperar_cliente(int socket_servidor)
{
	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);
	log_info(logger, "Se conecto un cliente");

	return socket_cliente;
}

int recibir_operacion(int socket_cliente)
{
	int cod_op;
	if (recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}



//recibe un mensaje del servidor
void recibir_mensaje_desde_cliente(int socket_cliente)
{
	int size;
	char *buffer = recibir_buffer(&size, socket_cliente);
	log_info(logger, "Se recibio mensaje del servidor %s", buffer);
	free(buffer);
}

void recibir_mensaje(int socket_cliente, char *nombreServidor)
{
	int size;
	char *buffer = recibir_buffer(&size, socket_cliente);
	log_info(logger, "Se conecto %s al servidor %s", buffer, nombreServidor);
	free(buffer);
}


void terminar_programa(int conexion, t_log *logger, t_config *config)
{
	log_destroy(logger);
	config_destroy(config);
	liberar_conexion(conexion);
}

int crear_conexion(char *ip, char *puerto) // para cliente
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	getaddrinfo(ip, puerto, &hints, &server_info);

	int socket_cliente = socket(server_info->ai_family,
								server_info->ai_socktype,
								server_info->ai_protocol);

	// Ahora que tenemos el socket, vamos a conectarlo
	connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);

	freeaddrinfo(server_info);

	return socket_cliente;
}

void esperar_multiples_conexiones(int server_fd, char *servidor)
{
	while (1)
	{
		pthread_t thread;
		int *fd_conexion_ptr = malloc(sizeof(int));
		if (!fd_conexion_ptr)
		{
			log_error(logger, "No se pudo reservar memoria para el nuevo cliente");
			continue;
		}

		*fd_conexion_ptr = accept(server_fd, NULL, NULL);
		if (*fd_conexion_ptr == -1)
		{
			log_error(logger, "Fallo al aceptar cliente");
			free(fd_conexion_ptr);
			continue;
		}

		log_info(logger, "Nuevo cliente \"%d\" conectado al servidor \"%s\"", *fd_conexion_ptr, servidor);

		datos_cliente_t *datos = malloc(sizeof(datos_cliente_t));
		datos->fd_conexion_ptr = fd_conexion_ptr;
		datos->servidor = servidor; // cuidado si es string local

		pthread_create(&thread, NULL, atender_cliente, (void *)datos);
		pthread_detach(thread); // No necesitamos esperar a que termine el hilo
	}
}


void *atender_cliente(void *datosSinTipo)
{ //***************************
	datos_cliente_t *datos = (datos_cliente_t *)datosSinTipo;
	int fd_conexion = *(datos->fd_conexion_ptr);
	char *servidor = datos->servidor;
	// (*datos).fd_conexion_ptr == datos->fd_conexion_ptr
	free(datos); // Liberamos memoria reservada

	t_list *lista;

	

	while (1)
	{
		int cod_op = recibir_operacion(fd_conexion);

		switch (cod_op)
		{
		case MENSAJE:
			recibir_mensaje(fd_conexion, servidor);
			char* mensaje = "Hola desde servidor";//**********************************
			enviar_mensaje(mensaje,fd_conexion);
			t_usar_io* prueba=malloc(sizeof(t_usar_io));
			prueba ->pid= 2001;
			prueba->tiempo=100;
			enviar_usar_io(prueba,fd_conexion);		
			free(prueba);								
			break;
		case PAQUETE:
			lista = recibir_paquete(fd_conexion);
			log_info(logger, "Me llegaron los siguientes mensajes de fd=%d:", fd_conexion);
			list_iterate(lista, (void *)iterator);
			break;
		case -1:
			log_warning(logger, "Cliente desconectado: fd=%d", fd_conexion);
			close(fd_conexion); // Cerramos conexión
			return NULL;
		default:
			log_warning(logger, "Operación desconocida recibida del cliente: fd=%d", fd_conexion);
			break;
		}
	}

	return NULL;
}


void iterator(char *value)
{
	log_info(logger, "%s", value);
}


void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}

//funcion hecha para probar el envio de estructuras
void enviar_usar_io(t_usar_io* dato_a_enviar,int conexion){
	t_buffer* aux = NULL;
	aux = usar_io_serializar(dato_a_enviar);
	empaquetar_y_enviar(USAR_IO,aux,conexion);
	liberar_buffer(aux);
}
