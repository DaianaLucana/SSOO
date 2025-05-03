#include <utils/hello.h>

void atenderConexionIO(t_config *config);
void atenderConexionCPUDispatch(t_config *config);
void atenderConexionCPUInterrumpt(t_config *config);


int main(int argc, char *argv[])
{
    saludar("kernel");

    t_config *config;
    char * proceso_pseudocodigo = argv[1];
    char * tamanio_proceso = argv[2];

    t_queue * colaNew = queue_create();
    t_queue * colaREady = queue_create();
    t_queue * colaExec = queue_create();
    pthread_t hiloServidorIO;
    pthread_t hiloServidorCPUDispatch;
    pthread_t hiloServidorCPUInterrumpt;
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
    
    crear_pcb(1);


    if(algoritmo_corto_plazo == "FIFO"){
        pthread_create(&hiloPlanificadorLargoPlazo, NULL, planificador_largo_plazo, config);
        pthread_create(&hiloPlanificadorCortoPlazo, NULL, planificador_corto_plazo, config);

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
    


    pthread_create(&hiloServidorIO, NULL, (void *)atenderConexionIO, config);
    pthread_create(&hiloServidorCPUDispatch, NULL, (void *)atenderConexionCPUDispatch, config);
    pthread_create(&hiloServidorCPUInterrumpt, NULL, (void *)atenderConexionCPUInterrumpt, config);


    pthread_join(hiloServidorIO, NULL);
    pthread_join(hiloServidorCPUDispatch, NULL);
    pthread_join(hiloServidorCPUInterrumpt, NULL);

    /* --------------------------------------*/

    terminar_programa(fd_conexion_memoria, logger, config);

    return EXIT_SUCCESS;
}






void atenderConexionIO(t_config *config)
{
    
    char *puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");

    int server_fd = iniciar_servidor(puerto_escucha_io,"io");

    esperar_multiples_conexiones(server_fd,"ESCUCHA_IO");
}

void atenderConexionCPUDispatch(t_config *config)
{

    char *puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");

    int server_fd = iniciar_servidor(puerto_escucha_io,"dispatch");

    esperar_multiples_conexiones(server_fd,"DISPATCH(CPU)");
}

void atenderConexionCPUInterrumpt(t_config *config)
{

    char *puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");

    int server_fd = iniciar_servidor(puerto_escucha_interrupt,"interrupt");

    esperar_multiples_conexiones(server_fd,"INTERRUPT(CPU)");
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

    //s


}


void planificador_corto_plazo(){



}

//funciones syscalls aca abajo
//INIT_PROC
//IO
