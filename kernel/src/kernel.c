#include <utils/hello.h>


int main(int argc, char* argv[]) {
    saludar("kernel");

    t_log* logger;
	t_config* config;


    logger = iniciar_logger("kernel.log","logKERNEL");

	log_info(logger, "Hola soy un log de cpu que sirve para ver si esta inicializado");
    
    config = iniciar_config("/home/utnso/TrabajoPractico/tp-2025-1c-Grupo-Piratas-Del-Kernel/kernel/kernel.config");


    char* ip = config_get_string_value(config	,"IP_MEMORIA");
    char* puerto = config_get_string_value(config	,"PUERTO_MEMORIA");
    //conexion memoria
    int fd_conexion_memoria = crearConexion(ip,puerto);
    
    // enviar_mensaje(memoria,fd_conexion_memoria); solo pide conexiones el primer checkpoint

    

	log_destroy(logger);
	config_destroy(config);
	close(fd_conexion_memoria);


    return 0;
}





int crearConexion(char* ip,char* puerto)
{
    struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM; //PROTCOLO TCP
	// hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.

	int socket_cliente = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);
	// Ahora que tenemos el socket, vamos a conectarlo
	int err = connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);

	freeaddrinfo(server_info);

	return socket_cliente;
}



void* serializar_paquete(t_paquete* paquete, int bytes)
{
	void * magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return magic;
}

void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE ;//mensaje
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);
}

void eliminar_paquete(t_paquete* paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

t_paquete* crear_paquete(void)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}

void crear_buffer(t_paquete* paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}


