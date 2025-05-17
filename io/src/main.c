#include "utils/hello.h"

int main(int argc, char* argv[]) {
    saludar("io");

	int conexion;
	char* ip;
	char* puerto;
	char* dispositivo_io_conectado = argv[1];
	
	logger = iniciar_logger("io.log", "IO_LOGGER");
	t_config* config = iniciar_config("./io.config");
	
	log_info(logger, "El logger se inició correctamente");

	ip = config_get_string_value(config, "IP_KERNEL");
	puerto = config_get_string_value(config, "PUERTO_KERNEL");	

	log_info(logger, "Dispositivo conectado: %s", dispositivo_io_conectado);
	
	// Creamos una conexión hacia el servidor
	conexion = crear_conexion(ip, puerto);
	
	// Enviamos al servidor un mensaje con el dispositivo que se conecto
	enviar_mensaje_codigo_operacion(dispositivo_io_conectado, conexion,HANDSHAKE_IO);
	int codOperacion = recibir_operacion(conexion);
    if(codOperacion == MENSAJE){
    recibir_mensaje_desde_cliente(conexion);
    }

	terminar_programa(conexion, logger, config);
}