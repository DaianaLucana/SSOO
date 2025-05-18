#ifndef INTERFAZ_H_
#define INTERFAZ_H_


#include <utils/hello.h>

extern const char* ESTADOS_PROCESO[];
extern const int CANT_ESTADOS;
extern t_queue * colaNew;
extern t_queue * colaReady;
extern t_queue * colaExec;
extern uint32_t pid;
extern pthread_mutex_t MUTEX_COLA_READY;
extern pthread_mutex_t MUTEX_COLA_NEW;
extern pthread_mutex_t MUTEX_COLA_EXIT;
extern pthread_mutex_t MUTEX_LISTA_CPUS;
extern t_list* lista_dispositivos_io;
extern t_list* lista_cpus;


typedef struct {
	char* algoritmo_largo_plazo;
	char* nombreArchivo;
    uint32_t tamanioBytes;
	uint32_t pid;
	char * ip_memoria;
	char* puerto_memoria;
} datos_para_planificador;

void llenarDatosParaThread(t_datos_thread_servidor* datos,t_config* config,char* puerto,char* nombreServidor,char* tipoDePuerto);



pcb* crear_pcb(uint32_t pid,char* archivo_proceso,uint32_t tamanio_archivo_proceso);


void planificador_largo_plazo(void* datos_para_planificador);
void planificador_corto_plazo();

void iniciar_mutex();
void finalizar_mutex();

void iniciar_mutex();

void finalizar_mutex();


char* validarConMemoria(char* ,uint32_t ,uint32_t ,char* ,char* );

void push_cola_new(pcb* pcb_proceso);
pcb* pop_cola_new();

void push_cola_ready(pcb* pcb_proceso);

pcb* pop_cola_ready();

void planificador_largo_plazo_fifo(char*,uint32_t,uint32_t,char*,char*);

void paquete_proceso_memoria(int,uint32_t,char*,uint32_t);

char* recibir_mensaje_desde_cliente_memoria_kernel(int);

void *atender_cliente_kernel(void *datosSinTipo);


void atenderConexion_io(void* datosServidorSinTipo);

void atenderConexion_de_cpu(void* datosServidorSinTipo);

void agregar_io(dispositivo_io* );

void esperar_multiples_conexiones_io(int server_fd, char *servidor);

void esperar_multiples_conexiones_de_cpu(int , char *);


dispositivo_io* recibir_io(int);

void *atender_cliente_cpu(void *datosSinTipo);

void *atender_cliente_io(void *datosSinTipo);

cpu_datos* recibir_cpu(int);

cpu_datos* buscar_cpu_por_id(char* id_cpu);

#endif
