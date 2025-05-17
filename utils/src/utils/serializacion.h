#ifndef SERIALIZACION_H
#define SERIALIZACION_H
//#include "hello.h"
#include<commons/collections/list.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include<readline/readline.h>

typedef enum {
	MENSAJE, //0
	PAQUETE, // 1
	USAR_IO, //2
	FINALIZACION_IO,//3
	DESCONEXION_IO,//4 o usar -1
	PROCESO//5
}op_code;


typedef struct {
	int size;  //tamaño del payload
	int offset; //desplazamiento del payload
	void* stream; //payload
} t_buffer;
///////
typedef struct {
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;


void crear_buffer(t_paquete *paquete);
t_paquete* crear_paquete(void);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
void paquete(int);
void enviar_mensaje(char* mensaje, int socket_cliente);
t_list* recibir_paquete(int);
void *serializar_paquete(t_paquete *paquete, int bytes);
t_buffer* crear_buffer_segun(int tamanio_a_enviar);
void aniadir_int_a_buffer(t_buffer* buffer,int dato);
void empaquetar_y_enviar(int codigo_op,t_buffer* buffer,int un_socket);

t_buffer* leer_buffer(int un_socket);
int buffer_leer_int(t_buffer*buffer);
void liberar_buffer(t_buffer* buff);
void* recibir_buffer(int*, int);


#endif