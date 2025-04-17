#include <utils/hello.h>

t_log* logger;
int main(int argc, char* argv[]) {
    saludar("kernel");

  
	t_config* config;


    logger = iniciar_logger("kernel.log","logKERNEL");

	log_info(logger, "Hola soy un log de kernel que sirve para ver si esta inicializado");
    
    config = iniciar_config("../kernel.config");
	

    char* ip_memoria = config_get_string_value(config	,"IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(config	,"PUERTO_MEMORIA");
    //conexion memoria
    int fd_conexion_memoria = crearConexion(ip_memoria,puerto_memoria);


    // enviar_mensaje(memoria,fd_conexion_memoria); solo pide conexiones el primer checkpoint
	// KERNEL SERVIDOR

// 	crearServerParaCPUIO(config);
   

// 	int server_fd = iniciar_servidor(puertoEscucha);
// 	log_info(logger, "Servidor memoria listo para recibir al cliente");


// while (1) {
//      pthread_t thread;
//      int *fd_conexion_ptr = malloc(sizeof(int));
//      *fd_conexion_ptr = esperar_cliente(server_fd,logger);
//      pthread_create(&thread,
//                     NULL,
//                     (void*) atender_cliente,
//                     fd_conexion_ptr);
//      pthread_detach(thread);
// }




	log_destroy(logger);
	config_destroy(config);
	close(fd_conexion_memoria);


	return EXIT_SUCCESS;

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
// void* escuchar_ejecucion_cpus(int *servidorDispatch){




// }

// void* escuchar_interrupciones_cpus(int *servidorInterrupt){
	
// }

// void* escuchar_ios(int *servidorIO){
	
// }

// void crearServerParaCPUIO(t_config* config;){
// 	char* puertoDispatch = config_get_string_value(config,"PUERTO_ESCUCHA_DISPATCH");
// 	char* puertoInterrupt = config_get_string_value(config,"PUERTO_ESCUCHA_INTERRUPT");
// 	char* puertoIO = config_get_string_value(config,"PUERTO_ESCUCHA_IO");
// 	//conexion con kernel server de escucha
//   	int servidorDispatch = iniciar_servidor(puertoDispatch);
//   	int servidorInterrupt = iniciar_servidor(puertoInterrupt);
//   	int servidorIO = iniciar_servidor(puertoIO);

// 	pthread_t hilo_aceptar_cpu_ejec,hilo_aceptar_cpu_interrupt,hilo_aceptar_io;

// 	pthread_create(&hilo_aceptar_cpu_ejec, NULL, (void*)escuchar_ejecucion_cpus, &servidorDispatch);

// 	// Hilo 2: acepta conexiones de CPUs (interrupciones)
// 	pthread_create(&hilo_aceptar_cpu_interrupt, NULL, (void*)escuchar_interrupciones_cpus, &servidorInterrupt);

// 	// Hilo 3: acepta conexiones de IOs
// 	pthread_create(&hilo_aceptar_io, NULL, (void*)escuchar_ios, &servidorIO);

// 	pthread_join(hilo_aceptar_cpu_ejec,NULL);
// 	pthread_join(hilo_aceptar_cpu_interrup,NULL);
// 	pthread_join(hilo_aceptar_io,NULL);


// }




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
	// codOperacion | tamanioDEldato | 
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


