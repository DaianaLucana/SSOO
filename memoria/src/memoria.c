#include <utils/hello.h>
#include <auxiliaresMemoria.h>
#include <liberarRecursosMemoria.h>

t_dictionary* dicc_pids_con_instrucciones; //para que pueda ser usada por distintos modulos, la declaro globalmente
pthread_mutex_t mutex_diccionario_instrucciones; // Definición del mutex

//EL VALUE DEL DICCIONARIO VA A TENER QUE SER UN TAD CON LA LISTA Y EL PID (QUE ES EL PID).
//Por ende termina siendo al pedo tener un diccionario me parece

int main(int argc, char* argv[]){
    saludar("memoria");

	//Inicializo el diccionario para guardar los pids y las instrucciones
	dicc_pids_con_instrucciones = dictionary_create();
	
	// Inicializo el mutex
	pthread_mutex_init(&mutex_diccionario_instrucciones, NULL);

	t_config* config;

    logger = iniciar_logger("memoria.log","MEMORIA_LOGGER");
	log_info(logger, "Hola soy el server de memoria");
    
	//Inicializo config
    config = iniciar_config("./memoria.config");

    //Obtengo valores del config
    char* puertoEscucha = config_get_string_value(config,"PUERTO_ESCUCHA");
	char* pathInstrucciones = config_get_string_value(config,"PATH_INSTRUCCIONES");

	int server_fd = iniciar_servidor(puertoEscucha,"memoria");
	log_info(logger, "Servidor memoria listo para recibir al cliente");

	while (1) {
		pthread_t thread;
		int *fd_conexion_ptr = malloc(sizeof(int));
		*fd_conexion_ptr = esperar_cliente(server_fd); //hace accept
	
		// Creamos tipo de datos para que al atender cliente ademas de tener la conexion sepa que servidor es
		datos_cliente_t* datosCliente = malloc(sizeof(datos_cliente_t));
		datosCliente->fd_conexion_ptr=fd_conexion_ptr;
		datosCliente->servidor="MEMORIA";
		datosCliente->path = pathInstrucciones;
		// free para fd_conexion_ptr en "enviar_mensaje", y para servidor en "recibir_mensaje" (en atender_cliente)
		
		// Creamos el hilo para atender al cliente
		pthread_create(&thread,NULL,(void*) atender_cliente,(void*) datosCliente);
		pthread_detach(thread); // Significa: La memoria asociada al hilo puede ser liberada cuando el hilo termina
	}

	log_destroy(logger);
	config_destroy(config);
	destruir_diccionario_instrucciones();
	pthread_mutex_destroy(&mutex_diccionario_instrucciones);
	//terminar_programa(NULL, logger, config); Es necesario hacer algo de esto?

	return EXIT_SUCCESS;
}



