#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

#include<signal.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>

//#include<string.h>
#include<assert.h>
#include <stdio.h>
//#include <stdlib.h>
#include <pthread.h>
#include "serializacion.h"
#include "usar_io.h"


// typedef struct {
// 	int size;
// 	void* stream;
// } t_buffer;

////////

typedef struct {
    int* fd_conexion_ptr;
    char* servidor;
} datos_cliente_t;


extern t_log* logger;


int crear_conexion(char* ip, char* puerto);
void liberar_conexion(int socket_cliente);
int esperar_cliente(int);
void recibir_mensaje(int,char*);
void recibir_mensaje_desde_cliente(int);
int recibir_operacion(int);
void esperar_multiples_conexiones(int server_fd,char* tipoDePuerto);
t_config* iniciar_config(char* ruta);
// void leer_consola(t_log*);

void terminar_programa(int, t_log*, t_config*);

t_log* iniciar_logger(char* nombreArchivo,char* nombreProceso);
int iniciar_servidor(char* puerto,char* nombreServidor);
void iterator(char* value);
void *atender_cliente(void *datosSinTipo);
void enviar_usar_io(t_usar_io* dato_a_enviar,int conexion);

/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/

void saludar(char* quien);

#endif
