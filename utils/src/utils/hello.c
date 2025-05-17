#include <utils/hello.h>

void saludar(char *quien)
{
	printf("Hola desde %s!!\n", quien);
}

t_log *logger;

/////////////////////////////////// INICIO SECCION INICIAR ///////////////////////////////////////
int iniciar_servidor(char *puerto, char *nombreServidor)
{
	int socket_servidor;

	struct addrinfo hints;
	struct addrinfo *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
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

/////////////////////////////////// FIN SECCION INICIAR ///////////////////////////////////////

/////////////////////////////////// INICIO SECCION RECIBIR ///////////////////////////////////////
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

void *recibir_buffer(int *size, int socket_cliente)
{
	void *buffer;

	recv(socket_cliente, size, sizeof(int), MSG_WAITALL); // recv en este caso es bloqueante por waitall, xq espera a que llegue por socket la cant de bytes del 3er param
	//y como sabe que lo que viene el size, justamente en size pone el valor del tamaño del buffer, y en buffer el buffer entero
	buffer = malloc(*size);
	recv(socket_cliente, buffer, *size, MSG_WAITALL);

	return buffer;
}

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


char* recibir_mensaje_desde_cliente_memoria_kernel(int socket_cliente, char *nombreServidor)
{
	int size;
	char *buffer = recibir_buffer(&size, socket_cliente); //liberar
	return buffer;
}

t_list *recibir_paquete(int socket_cliente)
{
	int size;
	int desplazamiento = 0;
	void *buffer;
	t_list *valores = list_create();
	int tamanio;

	buffer = recibir_buffer(&size, socket_cliente);
	while (desplazamiento < size)
	{
		memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
		desplazamiento += sizeof(int);
		char *valor = malloc(tamanio);
		memcpy(valor, buffer + desplazamiento, tamanio);
		desplazamiento += tamanio;
		list_add(valores, valor);
	}
	free(buffer);
	return valores;
}

t_info_nuevo_proceso *recibir_nuevo_proceso(int socket_cliente) 
{											
	/****************************************************************************************************************************
	Aca, en un principio, memoria va a recibir datos para crear un proceso, por eso se llama recibir_nuevo_proceso
	Solo espera su PID, nombre del archivo pseudocodigo y tamanio del archivo, pero para recibir el nombre, debo tener antes su tamanio...
	... entonces agrego esa variable de tipo "int" al TAD "t_info_nuevo_proceso". 
	
	Y algo que puede servir a futuro es agregar el PC (Program Counter) para saber en que instruccion estoy en caso de que esto se use...
	... para la cpu (aunque habria que cambiar el nombre de la funcion, sacandole "nuevo" ya que no se recibirian solo procesos nuevos)... 
	...o sino se puede agregar otro codigo de operacion y crear otra funcion(pero repetiriamos codigo).
	
	Previamente en el while se recibió el cod_op, por lo que ya se que es un proceso
	Conclusion: X ahora pido TAMANIO DE BUFFER, luego PID, tamanio de nombre del archivo, luego nombre del archivo y luego el tamanio del archivo
	*****************************************************************************************************************************/
	t_info_nuevo_proceso* info_proceso = malloc(sizeof(t_info_nuevo_proceso)); //LIBERAR MEMORIA DESPUES <-----------------
	int size;
	int desplazamiento = 0;
	void *buffer = recibir_buffer(&size, socket_cliente); //recibo el tamaño en size y el buffer en buffer

	//des_serializo el buffer que contiene el nuevo proceso
	desplazamiento = des_serializar_buffer_nuevo_proceso(buffer, size, info_proceso);
	
	if(desplazamiento != size){
		log_error(logger, "Error al recibir el proceso, tamanios no coinciden");
		free(buffer);
		free(info_proceso->nombre_archivo);
		free(info_proceso);
		return NULL;
	}

	free(buffer);
	return info_proceso;
}

/////////////////////////////////// FIN SECCION RECIBIR ///////////////////////////////////////

/////////////////////////////////// INICIO SECCION ENVIAR ///////////////////////////////////////
void enviar_mensaje(char *mensaje, int socket_cliente)
{
	t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2 * sizeof(int);

	void *a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);
}


void enviar_mensaje_codigo_operacion(char *mensaje, int socket_cliente,op_code codigoOperacion)
{
	t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = codigoOperacion;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2 * sizeof(int);

	void *a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);
}

void enviar_paquete(t_paquete *paquete, int socket_cliente)
{
	int bytes = paquete->buffer->size + 2 * sizeof(int);
	void *a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}

/////////////////////////////////// FINALIZA SECCION ENVIAR ///////////////////////////////////////

int esperar_cliente(int socket_servidor)
{
	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);
	log_info(logger, "Se conecto un cliente");

	return socket_cliente;
}

void *serializar_paquete(t_paquete *paquete, int bytes)
{
	void *magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento += sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento += sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento += paquete->buffer->size;

	return magic;
}
// esta funcion solo envia texto
void paquete(int conexion)
{
	char *leido;
	t_paquete *paquete = crear_paquete(PAQUETE);

	// Leemos y agregamos las lineas al paquete
	leido = readline("> ");
	while (strcmp(leido, "\0") != 0)
	{ // o strcmp(leido, "") != 0
		agregar_a_paquete(paquete, leido, strlen(leido) + 1);
		free(leido);
		leido = readline("> ");
	}

	free(leido);
	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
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

 void *atender_cliente(void *datosSinTipo)
{
	datos_cliente_t *datos = (datos_cliente_t *)datosSinTipo;
	int fd_conexion = *(datos->fd_conexion_ptr);
	char *servidor = datos->servidor;
	char *pathInstrucciones = datos->path; // path de instrucciones (lo necesita memoria)
	// (*datos).fd_conexion_ptr == datos->fd_conexion_ptr   (RECORDANDO UN POCO LA SINTAXIS)
	
	free(datos->fd_conexion_ptr);
	free(datos); // Liberamos memoria reservada

	t_list *lista;

	while (1) //habria que agregar una condicion de salida para cortar el programa manualmente
	{
		int cod_op = recibir_operacion(fd_conexion);

		switch (cod_op)
		{
		case MENSAJE:
			recibir_mensaje(fd_conexion, servidor);
			char* mensaje = "Hola desdeservidor";
			enviar_mensaje(mensaje,fd_conexion);									
			break;
		case PROCESO:
			t_info_nuevo_proceso* info_proceso = recibir_nuevo_proceso(fd_conexion); //leer descripcion en recibir_nuevo_proceso
			log_info(logger, "Recibi un proceso de fd=%d", fd_conexion);
			//CHE HAY ESPACIO , SI HAY ESPACIO 

			//guardar_instrucciones(info_proceso,pathInstrucciones); // Guardar el proceso en una lista de procesos
			
			
			enviar_mensaje("OK", fd_conexion); //Enviar mensaje de confirmación al cliente

			// Lo de arriba es PROCESAR EL PROCESO RECIBIDO: Generar un diccionario con PID y una lista de instrucciones?
			// Las instrucciones se pueden guardar en una lista de strings y se sacan con el path concatenado con el nombre del archivo.
			//debo crear el path
			free(info_proceso->nombre_archivo);
			free(info_proceso);
			break;
		case CPU:
		
			// dispositivo_cpu* cpu = recibir_cpu(fd_conexion);

			// agregar_cpu(cpu);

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
		datos->path = NULL; // Inicializo en NULL, se puede cambiar luego

		pthread_create(&thread, NULL, atender_cliente, (void *)datos);
		pthread_detach(thread); // No necesitamos esperar a que termine el hilo
	}
}

void crear_buffer(t_paquete *paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

t_paquete *crear_paquete(op_code codigoOperacion)
{
	t_paquete *paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = codigoOperacion;
	crear_buffer(paquete);
	return paquete;
}

void agregar_a_paquete(t_paquete *paquete, void *valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
}

void eliminar_paquete(t_paquete *paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}

void leer_consola()
{
	char* leido;

	// La primera te la dejo de yapa
	leido = readline("> ");

	// El resto, las vamos leyendo y logueando hasta recibir un string vacío
	while(leido != NULL && strcmp(leido, "") != 0){
		leido = readline("> ");
	}

	free(leido);

	// ¡No te olvides de liberar las lineas antes de regresar!

}

int des_serializar_buffer_nuevo_proceso(void* buffer, int size, t_info_nuevo_proceso* info_proceso)
{
	int desplazamiento = 0;
	memcpy(&(info_proceso->pid), buffer + desplazamiento, sizeof(int)); //recibo el pid
	desplazamiento += sizeof(int);
	memcpy(&(info_proceso->tamanio_nombre_archivo), buffer + desplazamiento, sizeof(int)); //recibo el tamanio del nombre del archivo
	desplazamiento += sizeof(int);
	info_proceso->nombre_archivo = malloc(info_proceso->tamanio_nombre_archivo); //DEBO LIBERAR DESPUES <-------------------
	memcpy(info_proceso->nombre_archivo, buffer + desplazamiento, info_proceso->tamanio_nombre_archivo); //recibo el nombre del archivo
	desplazamiento += info_proceso->tamanio_nombre_archivo;
	memcpy(&(info_proceso->tamanio_bytes_archivo), buffer + desplazamiento, sizeof(int)); //recibo el tamanio del archivo
	desplazamiento += sizeof(int);

	return desplazamiento; //devuelvo el desplazamiento para saber si se recibio todo el buffer (comparando con el size)
}
