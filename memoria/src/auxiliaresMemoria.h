#ifndef AUXILIARES_MEMORIA_H
#define AUXILIARES_MEMORIA_H
#include <utils/hello.h>

/* Tal vez lo use cuando sea necesario el tamanio de bytes
typedef struct {
    t_list* listaInstrucciones; // Lista de instrucciones
    uint32_t tamanio_bytes; // Tamaño del archivo, tiene sentido?
} instrucciones_y_tamanio_archivo_t;
*/

//GENERICOS
void* atender_cliente(void* datos_cliente);
char* guardar_proceso(t_info_nuevo_proceso* info_proceso,char* pathInstrucciones);
char* buscar_instruccion(uint32_t pid, uint32_t pc);
void imprimir_diccionario_instrucciones(t_dictionary*);
char* destruirProceso(char* pid);
void leer_lineas_archivo(FILE* archivo, t_list* lista_instrucciones);

//RECIBIR COSAS

t_peticion_instruccion* recibir_peticion_instruccion(int socket_cliente);

//DES_SERIALIZAR COSAS
//uint32_t des_serializar_buffer_nuevo_proceso(void* buffer, uint32_t size, t_info_nuevo_proceso* info_proceso);
uint32_t des_serializar_buffer_peticion_instruccion(void* buffer, uint32_t size, t_peticion_instruccion* info_peticion_instruccion);

extern t_dictionary* dicc_pids_con_instrucciones; //su key es el pid y el valor es un puntero a la estructura pid_instrucciones_t
extern pthread_mutex_t mutex_diccionario_instrucciones;

#endif