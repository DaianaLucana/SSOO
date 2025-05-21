#ifndef INTERFAZ_H_
#define INTERFAZ_H_


#include <utils/hello.h>

extern const char* ESTADOS_PROCESO[];
extern const int CANT_ESTADOS;
extern t_queue * colaNew;
extern t_queue * colaReady;
extern t_queue * colaExec;
extern t_queue * colaSuspReady;
extern uint32_t pid;
extern pthread_mutex_t MUTEX_COLA_READY;
extern pthread_mutex_t MUTEX_COLA_NEW;
extern pthread_mutex_t MUTEX_COLA_EXEC;
extern pthread_mutex_t MUTEX_LISTA_CPUS;
extern pthread_mutex_t MUTEX_PID;
extern datos_para_planificador *datos_planificador; 
extern sem_t sem_nuevo_proceso;
extern sem_t sem_ready;
extern sem_t sem_cpu_libre; 
extern t_list* lista_dispositivos_io;
extern t_list* lista_cpus;

typedef struct {
	char* algoritmo_largo_plazo;
	char* algoritmo_corto_plazo;
	char * ip_memoria;
	char* puerto_memoria;
} datos_para_planificador;

void llenarDatosParaThread(t_datos_thread_servidor* datos,t_config* config,char* puerto,char* nombreServidor,char* tipoDePuerto);



pcb* crear_pcb(uint32_t ,char*,uint32_t);


void planificador_largo_plazo();
void planificador_corto_plazo();

void iniciar_semaforos();
void finalizar_semaforos();
cpu_datos* seleccionar_cpu_libre();
void enviar_proceso_a_cpu(cpu_datos* cpu,pcb* proceso);
void marcar_cpu_ocupada(cpu_datos* cpu);

char* validarConMemoria(char* ,uint32_t ,uint32_t ,char* ,char* );
void incrementar_veces_en(pcb_t* pcb,int estado);
void push_cola_new(pcb* pcb_proceso);
pcb* pop_cola_new();

void push_cola_ready(pcb* pcb_proceso);

pcb* pop_cola_ready();

void push_cola_exec(pcb* pcb_proceso);

pcb* pop_cola_exec();


void planificador_largo_plazo_fifo(char*,char*);

void enviar_paquete_proceso_memoria(int,uint32_t,char*,uint32_t);
void enviar_paquete_proceso_cpu(int conexion,uint32_t pid,uint32_t pc);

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

uint32_t obtener_pid();

dispositivo_tiempo* recibir_tiempo_dispositivo(int fd_conexion);

void syscall_io(char* dispositivo,uint32_t tiempo);
#endif
