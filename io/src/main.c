#include "utils/hello.h"
#include "io_controlador.h"

int fd_conexion_kernel;

int main(int argc, char* argv[]) {
    saludar("io");


	char* ip_kernel;
	char* puerto_kernel;
	char* dispositivo_io_conectado = argv[1];
	t_usar_io* datos_a_usar;
	t_config* config = iniciar_config("./io.config");

	signal(SIGINT, desconectar_io);
    signal(SIGTERM, desconectar_io);

	logger = iniciar_logger("io.log", "IO_LOGGER");

	log_info(logger, "El logger se inició correctamente");

	ip_kernel = config_get_string_value(config, "IP_KERNEL");
	puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");	

	log_info(logger, "Dispositivo conectado: %s", dispositivo_io_conectado);
	
	// Creamos una conexión hacia el servidor, falta verificar la conexion??
	fd_conexion_kernel = crear_conexion(ip_kernel, puerto_kernel);

	// Enviamos al servidor un mensaje con el dispositivo que se conecto
	enviar_mensaje(dispositivo_io_conectado, fd_conexion_kernel);
	//recibimos el codigo de operacion enviamos por kernel
	
    

	while(1){
		
		int cod_operacion = recibir_operacion(fd_conexion_kernel);

		switch (cod_operacion){
			case USAR_IO:
				datos_a_usar = recibir_usar_io(fd_conexion_kernel);
				comenzar_uso(datos_a_usar);
				finalizar_uso(datos_a_usar,fd_conexion_kernel);
				datos_a_usar = NULL;
			break;
			case MENSAJE:
				recibir_mensaje_desde_cliente(fd_conexion_kernel);
			break;
		}
    	
	}

	terminar_programa(fd_conexion_kernel, logger, config);
}