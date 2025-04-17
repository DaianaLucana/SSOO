#include <main_kernel.h>
#include <pthread.h>

int main(int argc, char* argv[]) {
    saludar("kernel");

    logger = log_create("kernel.log", "KERNEL_LOG", 1, LOG_LEVEL_DEBUG);

    int server_fd = iniciar_servidor();
    log_info(logger, "Servidor listo para recibir clientes...");

    while (1) {
        pthread_t thread;
        int* fd_conexion_ptr = malloc(sizeof(int));
        if (!fd_conexion_ptr) {
            log_error(logger, "No se pudo reservar memoria para el nuevo cliente");
            continue;
        }

        *fd_conexion_ptr = accept(server_fd, NULL, NULL);
        if (*fd_conexion_ptr == -1) {
            log_error(logger, "Fallo al aceptar cliente");
            free(fd_conexion_ptr);
            continue;
        }

        pthread_create(&thread, NULL, atender_cliente, fd_conexion_ptr);
        pthread_detach(thread);  // No necesitamos esperar a que termine el hilo
    }

    return EXIT_SUCCESS;
}

void* atender_cliente(void* fd_conexion_void) {
    int fd_conexion = *(int*) fd_conexion_void;
    free(fd_conexion_void);  // Liberamos memoria reservada

    log_info(logger, "Nuevo cliente conectado: fd=%d", fd_conexion);

    t_list* lista;

    while (1) {
        int cod_op = recibir_operacion(fd_conexion);

        switch (cod_op) {
        case MENSAJE:
            recibir_mensaje(fd_conexion);
            break;
        case PAQUETE:
            lista = recibir_paquete(fd_conexion);
            log_info(logger, "Me llegaron los siguientes mensajes:");
            list_iterate(lista, (void*) iterator);
            break;
        case -1:
            log_warning(logger, "Cliente desconectado: fd=%d", fd_conexion);
            close(fd_conexion);  // Cerramos conexión
            return NULL;
        default:
            log_warning(logger, "Operación desconocida recibida del cliente: fd=%d", fd_conexion);
            break;
        }
    }

    return NULL;
}

void iterator(char* value) {
    log_info(logger, "%s", value);
}



/*
#include <main_kernel.h>

int main(int argc, char* argv[]) {
    saludar("kernel");

	logger = log_create("kernel.log", "KERNEL_LOG", 1, LOG_LEVEL_DEBUG);

	int server_fd = iniciar_servidor();
	log_info(logger, "Servidor listo para recibir al cliente");
	int cliente_fd = esperar_cliente(server_fd);

	while (1) {
		pthread_t thread;
		int *fd_conexion_ptr = malloc(sizeof(int));
		*fd_conexion_ptr = accept(server_fd, NULL, NULL);
		pthread_create(&thread,
						NULL,
						(void*) atender_cliente,
						fd_conexion_ptr);
		pthread_detach(thread);
	}

	t_list* lista;
	while (1) {
		int cod_op = recibir_operacion(cliente_fd);
		switch (cod_op) {
		case MENSAJE:
			recibir_mensaje(cliente_fd);
			break;
		case PAQUETE:
			lista = recibir_paquete(cliente_fd);
			log_info(logger, "Me llegaron los siguientes mensajes: \n");
			list_iterate(lista, (void*) iterator);
			break;
		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
	return EXIT_SUCCESS;


}

void iterator(char* value) {
	log_info(logger,"%s", value);
}
*/