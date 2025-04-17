#include <main_io.h>

int main(int argc, char* argv[]) {
    saludar("io");

	int conexion;
	char* ip;
	char* puerto;
	char* dispositivo = argv[1];
	
	t_log* logger;
	
	t_config* config;

	logger = iniciar_logger();
	
	log_info(logger, "El logger se inició correctamente");

	/* ---------------- ARCHIVOS DE CONFIGURACION ---------------- */

	config = iniciar_config();

	ip = config_get_string_value(config, "IP_KERNEL");
	puerto = config_get_string_value(config, "PUERTO_KERNEL");	
	valor = config_get_string_value(config, "LOG_LEVEL");

	log_info(logger, "Dispositivo conectado: %s", dispositivo);
	
	/* ---------------- CONEXION AL SERVIDOR ---------------- */

	log_info(logger, "Escribir paquete de mensajes para enviar al servidor: ");
	// Creamos una conexión hacia el servidor
	conexion = crear_conexion(ip, puerto);

	// Enviamos al servidor un mensaje con el dispositivo que se conecto
	enviar_mensaje(dispositivo, conexion);

	// Armamos y enviamos el paquete
	paquete(conexion);

	terminar_programa(conexion, logger, config);
}

t_log* iniciar_logger(void) {
	t_log* nuevo_logger = log_create ("io.log", "LOGGER_IO", 1, LOG_LEVEL_INFO);

	if(nuevo_logger == NULL) {
		perror("Se produjo un error");
		exit(EXIT_FAILURE);
	}

	return nuevo_logger;
}

t_config* iniciar_config(void) {
	if(nuevo_config == NULL) {
		perror("No se encontró el archivo en el path especificado");
		exit(EXIT_FAILURE);
	}
	return nuevo_config;
}

void leer_consola(t_log* logger) {
	char* leido;

	leido = readline("> ");

	while(strcmp(leido, "\0") != 0) {		// o strcmp(leido, "") != 0
		log_info(logger, "%s", leido);
		free(leido);
		leido = readline("> ");
	}

	free(leido);
}

void paquete(int conexion) {
	char* leido;
	t_paquete* paquete = crear_paquete();

	// Leemos y agregamos las lineas al paquete
	leido = readline("> ");
	while(strcmp(leido, "\0") != 0) {		// o strcmp(leido, "") != 0
		agregar_a_paquete(paquete, leido, strlen(leido)+1);
		free(leido);
		leido = readline("> ");
	}

	free(leido);
	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
}

void terminar_programa(int conexion, t_log* logger, t_config* config) {
	log_destroy(logger);
	config_destroy(config);
	liberar_conexion(conexion);
}