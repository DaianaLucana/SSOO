#include <interfaz.h>


const char* ESTADOS_PROCESO[] = { "NEW", "READY", "EXEC", "BLOCKED", "EXIT" };
const int CANT_ESTADOS = 5;
t_queue * colaNew ;
t_queue * colaReady;
t_queue * colaExec ;
int pid = 0;
pthread_mutex_t MUTEX_COLA_READY;
pthread_mutex_t MUTEX_COLA_NEW;
pthread_mutex_t MUTEX_COLA_EXIT;


void planificador_corto_plazo(){

    // pcb* pcb_proceso = queue_pop(colaReady);


}


void planificador_largo_plazo(void* datos_pl){

    datos_para_planificador* dato_para_planificador = (datos_para_planificador *)datos_pl;

    char* algoritmo_corto_plazo = dato_para_planificador->algoritmo_largo_plazo;
    char* nombreArchivo = dato_para_planificador->nombreArchivo;
    int tamanioBytes = dato_para_planificador->tamanioBytes;
    int pidArchivo = dato_para_planificador->pid;
    char* puerto_memoria = dato_para_planificador->puerto_memoria;
    char* ip_memoria = dato_para_planificador->ip_memoria;

    if(strcmp(algoritmo_corto_plazo, "FIFO") == 0){
        planificador_largo_plazo_fifo(nombreArchivo,tamanioBytes,pidArchivo,puerto_memoria,ip_memoria);
    }
    else{
        //otro algoritmo todavia no implementado
    }
  
}




pcb* crear_pcb(int pid) {
    pcb* nuevo_pcb = malloc(sizeof(pcb));
    nuevo_pcb->pid = pid;
    nuevo_pcb->pc = 0;
    nuevo_pcb->listaMetricas = list_create();

    for (int i = 0; i < CANT_ESTADOS; i++) {
            metrica_estado_tiempo* metrica = malloc(sizeof(metrica_estado_tiempo));
            metrica->estado = strdup(ESTADOS_PROCESO[i]);
            metrica->cantidadDeVecesQueEstuvo = 0;
            metrica->milisegundos = 0;
            list_add(nuevo_pcb->listaMetricas, metrica);
        }

    return nuevo_pcb;
}




void iniciar_mutex() {
    pthread_mutex_init(&MUTEX_COLA_READY, NULL);
    pthread_mutex_init(&MUTEX_COLA_NEW, NULL);
}

void finalizar_mutex() {
    pthread_mutex_destroy(&MUTEX_COLA_READY);
    pthread_mutex_destroy(&MUTEX_COLA_NEW);
}


char* validarConMemoria(char* nombreArchivo,int tamanioBytes,int pid,char* puerto_memoria,char* ip_memoria){

    // int fd_conexion_memoria = crear_conexion(ip_memoria, puerto_memoria);

    // paquete_proceso_memoria(fd_conexion_memoria);



    // enviar_mensaje_memoria_inicializ ar(nombreArchivo,tamanioBytes);

        // recibir_mensaje_confirmacion_memoria();

    return "OK"; //hardcodeado hasta tener lo de memoria
}





void llenarDatosParaThread(t_datos_thread_servidor* datos,t_config* config,char* puerto,char* nombreServidor,char* tipoDePuerto)
{
    datos->config = config;
    datos->puerto = puerto;
    datos->nombreServidor = nombreServidor;
    datos->tipoDePuerto = tipoDePuerto;
}

void atenderConexion(void* datosServidorSinTipo)
{
    t_datos_thread_servidor* datosServidor = (t_datos_thread_servidor *)datosServidorSinTipo; // Cast a t_datos_thread_servidor
    t_config *config = datosServidor->config;
    char *puerto = datosServidor->puerto;
    char *nombreServidor = datosServidor->nombreServidor;
    char *tipoDePuerto = datosServidor->tipoDePuerto; // "ESCUCHA_IO", "DISPATCH(CPU)", "INTERRUPT(CPU)"

    char *puerto_escucha = config_get_string_value(config, puerto);
    int server_fd = iniciar_servidor(puerto_escucha, nombreServidor);
    esperar_multiples_conexiones(server_fd, tipoDePuerto);
}


void push_cola_new(pcb* pcb_proceso) {
    pthread_mutex_lock(&MUTEX_COLA_NEW); //NO SE SI ES NECSARIO UN MUTEX ACA...
    queue_push(colaNew, pcb_proceso);
    pthread_mutex_unlock(&MUTEX_COLA_NEW);
}

pcb* pop_cola_new() {
    pthread_mutex_lock(&MUTEX_COLA_NEW);
    pcb* p = queue_pop(colaNew);
    pthread_mutex_unlock(&MUTEX_COLA_NEW);
    return p;
}


void push_cola_ready(pcb* pcb_proceso) {
    pthread_mutex_lock(&MUTEX_COLA_READY);
    queue_push(colaReady, pcb_proceso);
    pthread_mutex_unlock(&MUTEX_COLA_READY);
}

pcb* pop_cola_ready() {
    pthread_mutex_lock(&MUTEX_COLA_READY);
    pcb* p = queue_pop(colaReady);
    pthread_mutex_unlock(&MUTEX_COLA_READY);
    return p;
}


void planificador_largo_plazo_fifo(char* nombre_archivo,int tamanio,int pid,char* puerto_memoria,char* ip_memoria){

   
    pcb* pcb_proceso = pop_cola_new();
    if(pcb_proceso != 0)
    {
        char* memoriaConEspacio = validarConMemoria(nombre_archivo,tamanio,pid,puerto_memoria,ip_memoria);
        if(strcmp(memoriaConEspacio, "OK") == 0){ // si devuelve 0 es que no hay espacio entonces no entra al if
            push_cola_ready(pcb_proceso);
        }
        else{
            //en este else tengo que esperar finalizacion de otro proceso para poder 
            //meterlo en memoria
        }
    }
    
}


void paquete_proceso_memoria(int conexion)
{
	char *leido;
	t_paquete *paquete = crear_paquete(PROCESO);

    agregar_a_paquete(paquete, leido, strlen(leido) + 1);
	
	

	free(leido);
	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
}