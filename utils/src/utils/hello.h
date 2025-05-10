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
#include<commons/collections/list.h>
#include<string.h>
#include<assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <commons/collections/queue.h>
#include <semaphore.h>
#include <pthread.h>
/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/

typedef enum {
	MENSAJE, //0
	PAQUETE // 1
}op_code;

typedef struct {
	int size;
	void* stream;
} t_buffer;

typedef struct {
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;

typedef struct {
    int* fd_conexion_ptr;
    char* servidor;
} datos_cliente_t;

typedef struct {
    char* estado;                  // Nombre del estado: "READY", "EXEC", etc.
    int cantidadDeVecesQueEstuvo; // Veces que el proceso estuvo en ese estado
    int milisegundos;             // Tiempo total en milisegundos en ese estado
} metrica_estado_tiempo;

typedef struct {
    int pid;               // Identificador único
    int pc;                // Program Counter
    t_list* listaMetricas; // Lista de MetricaEstadoTiempo*
} pcb;

typedef struct {
	pthread_t *hilo;
	t_config *config;
	char *puerto;
	char *nombreServidor;
	char *tipoDePuerto;
} t_datos_thread_servidor;

extern t_log* logger;

void* recibir_buffer(int*, int);
int crear_conexion(char* ip, char* puerto);
void enviar_mensaje(char* mensaje, int socket_cliente);
t_paquete* crear_paquete(void);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void liberar_conexion(int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
int esperar_cliente(int);
t_list* recibir_paquete(int);
void recibir_mensaje(int,char*);
void recibir_mensaje_desde_cliente(int);
int recibir_operacion(int);
void esperar_multiples_conexiones(int server_fd,char* tipoDePuerto);
t_config* iniciar_config(char* ruta);
// void leer_consola(t_log*);
void paquete(int);
void terminar_programa(int, t_log*, t_config*);
void* atender_cliente(void* datos_cliente);
void iterator(char* value);
t_log* iniciar_logger(char* nombreArchivo,char* nombreProceso);
int iniciar_servidor(char* puerto,char* nombreServidor);
void iterator(char* value);
void leer_consola();
void atenderConexion(void* datosServidorSinTipo);
void llenarDatosParaThread(t_datos_thread_servidor* datos,t_config* config,char* puerto,char* nombreServidor,char* tipoDePuerto);

/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/

void saludar(char* quien);

#endif
