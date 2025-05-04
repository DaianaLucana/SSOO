#include <utils/hello.h>


void planificador_largo_plazo();
void planificador_corto_plazo();
pcb* crear_pcb(int);
const char* ESTADOS_PROCESO[] = { "NEW", "READY", "EXEC", "BLOCKED", "EXIT" };
const int CANT_ESTADOS = 5;
t_queue * colaNew ;
t_queue * colaReady;
t_queue * colaExec ;
int pid = 0;


int main(int argc, char *argv[])
{
    saludar("kernel");

    t_config *config;
    char * proceso_pseudocodigo = argv[1];
    char * tamanio_proceso = argv[2];

    colaNew = queue_create();
    colaReady = queue_create();
    colaExec = queue_create();
    pthread_t hiloServidorIO;
    pthread_t hiloServidorCPUDispatch;
    pthread_t hiloServidorCPUInterrupt;
    pthread_t hiloPlanificadorLargoPlazo;
    pthread_t hiloPlanificadorCortoPlazo;

    logger = iniciar_logger("kernel.log", "KERNEL_LOGGER");

    log_info(logger, "Hola soy un log de kernel que sirve para ver si esta inicializado");

    config = iniciar_config("./kernel.config");

    /* ------- KERNEL COMO CLIENTE ------- */

    char *ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    char *puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");
    char* algoritmo_corto_plazo = config_get_string_value(config, "ALGORITMO_CORTO_PLAZO");




    
    leer_consola();

    //iniciar planificado largo plazo
    pid++;

    queue_push(colaNew,(void*)crear_pcb(pid));

    if(algoritmo_corto_plazo == "FIFO"){
        pthread_create(&hiloPlanificadorLargoPlazo, NULL, planificador_largo_plazo, NULL);
        pthread_create(&hiloPlanificadorCortoPlazo, NULL, planificador_corto_plazo, NULL);

        pthread_detach(hiloPlanificadorLargoPlazo);
        pthread_detach(hiloPlanificadorCortoPlazo);
    }
    //agarramos el proceso pasado por consola , lo añadimos a new
    //Si new no tiene otro proceso , incializamos eese proceso
    //le preguntamois a memoria si tiene espacio , si esta OK , lo pasamos a ready .

    //despues de pasarlo a ready viene la plnificacion corto plazo
    // en ella se selecciona el procesoa ejecutar , se agrega a la cola exec
    //y despues se enviará a uno de los módulos CPU (conectados y libres) 

    //recibimos el PID por parte del cpu y vemos si replanificar en caso de que la cpu mande "replanificar"

    
    


    // conexion memoria
    int fd_conexion_memoria = crear_conexion(ip_memoria, puerto_memoria);
    enviar_mensaje("KERNEL",fd_conexion_memoria);
    int codOperacion = recibir_operacion(fd_conexion_memoria);
    if(codOperacion == MENSAJE){
    recibir_mensaje_desde_cliente(fd_conexion_memoria);
    }

    /* ------- KERNEL COMO SERVIDOR ------- */

    // hilo para atender Conexion de IO
    
    
    //creo y reservo memoria para los tipos de datos de cada 
    t_datos_thread_servidor* datosServidorIO = malloc(sizeof(t_datos_thread_servidor));
    t_datos_thread_servidor* datosServidorCPUDispatch = malloc(sizeof(t_datos_thread_servidor));
    t_datos_thread_servidor* datosServidorCPUInterrupt = malloc(sizeof(t_datos_thread_servidor));

    //Le pongo datos a cada uno para pasarlos
    llenarDatosParaThread(datosServidorIO,config,"PUERTO_ESCUCHA_IO","io","ESCUCHA_IO");
    llenarDatosParaThread(datosServidorCPUDispatch,config,"PUERTO_ESCUCHA_DISPATCH","dispatch","DISPATCH(CPU)");
    llenarDatosParaThread(datosServidorCPUInterrupt,config,"PUERTO_ESCUCHA_INTERRUPT","interrupt","INTERRUPT(CPU)");

    pthread_create(&hiloServidorIO, NULL, (void *)atenderConexion, (void *)datosServidorIO);
    pthread_create(&hiloServidorCPUDispatch, NULL, (void *)atenderConexion, (void *)datosServidorCPUDispatch);
    pthread_create(&hiloServidorCPUInterrupt, NULL, (void *)atenderConexion, (void *)datosServidorCPUInterrupt);

    pthread_join(hiloServidorIO, NULL);
    pthread_join(hiloServidorCPUDispatch, NULL);
    pthread_join(hiloServidorCPUInterrupt, NULL);

    //Libero memoria de las estructuras
    free(datosServidorIO);
    free(datosServidorCPUDispatch);
    free(datosServidorCPUInterrupt);

    /* --------------------------------------*/

    terminar_programa(fd_conexion_memoria, logger, config);

    return EXIT_SUCCESS;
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


pcb* crear_pcb(int pid) {
    pcb* nuevo_pcb = malloc(sizeof(pcb));
    nuevo_pcb->pid = pid;
    nuevo_pcb->pc = 0;
 

    for (int i = 0; i < CANT_ESTADOS; i++) {
            metrica_estado_tiempo* metrica = malloc(sizeof(metrica_estado_tiempo));
            metrica->estado = strdup(ESTADOS_PROCESO[i]);
            metrica->cantidadDeVecesQueEstuvo = 0;
            metrica->milisegundos = 0;
            list_add(nuevo_pcb->listaMetricas, metrica);
        }

    return nuevo_pcb;
}



void planificador_largo_plazo(){

        pcb* pcb_proceso = queue_pop(colaNew);
            //valido con memoria isi es ok esto
        queue_push(colaReady,pcb_proceso);
}


void planificador_corto_plazo(){

    // pcb* pcb_proceso = queue_pop(colaReady);


}

//funciones syscalls aca abajo
//INIT_PROC
//IO
