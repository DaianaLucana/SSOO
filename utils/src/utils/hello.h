#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>
#include<commons/config.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/
typedef enum
{
	MENSAJE, //0
	PAQUETE// 1
}op_code;

typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;



void saludar(char* quien);
t_config* iniciar_config(char* ruta);
t_log* iniciar_logger(char* nombreArchivo,char* nombreProceso);
int esperar_cliente(int socket_servidor,t_log* logger);

#endif
