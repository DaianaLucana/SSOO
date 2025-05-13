#ifndef INTERFAZ_H_
#define INTERFAZ_H_


#include <utils/hello.h>

extern const char* ESTADOS_PROCESO[];
extern const int CANT_ESTADOS;
extern t_queue * colaNew;
extern t_queue * colaReady;
extern t_queue * colaExec;
extern int pid;
extern pthread_mutex_t MUTEX_COLA_READY;
extern pthread_mutex_t MUTEX_COLA_NEW;
extern pthread_mutex_t MUTEX_COLA_EXIT;


typedef struct {
	char* algoritmo_largo_plazo;
	char* nombreArchivo;
    int tamanioBytes;
	int pid;
	char * ip_memoria;
	char* puerto_memoria;
} datos_para_planificador;

void llenarDatosParaThread(t_datos_thread_servidor* datos,t_config* config,char* puerto,char* nombreServidor,char* tipoDePuerto);
void atenderConexion(void* datosServidorSinTipo);


pcb* crear_pcb(int pid);


void planificador_largo_plazo(void* datos_para_planificador);
void planificador_corto_plazo();

void iniciar_mutex();
void finalizar_mutex();

void iniciar_mutex();

void finalizar_mutex();


char* validarConMemoria(char* ,int ,int ,char* ,char* );

void push_cola_new(pcb* pcb_proceso);
pcb* pop_cola_new();

void push_cola_ready(pcb* pcb_proceso);

pcb* pop_cola_ready();

void planificador_largo_plazo_fifo(char*,int,int,char*,char*);

void paquete_proceso_memoria(int conexion);


#endif