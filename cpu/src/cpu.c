#include <utils/hello.h>

int main(int argc, char* argv[]) {
    t_log* logger;
	t_config* config;


    logger = iniciar_logger("cpu.log","logCPU");


	// log_info("tp0.log","Hola! SOy un log",1,LOG_LEVEL_INFO);
	log_info(logger, "Hola soy un log de cpu que sirve para ver si esta inicializado");
    
    config = iniciar_config("/home/utnso/TrabajoPractico/tp-2025-1c-Grupo-Piratas-Del-Kernel/cpu/cpu.config");

    //conexion con 
	



	log_destroy(logger);
	config_destroy(config);

    saludar("cpu");
    return 0;
}


