#include <interfaz.h>


const char* ESTADOS_PROCESO[] = { "NEW", "READY", "EXEC", "BLOCKED", "EXIT","SUSP.READY","SUSP.BLOCKED" };
const int CANT_ESTADOS = 5;
t_queue * colaNew ;
t_queue * colaReady;
<<<<<<< HEAD
t_list* listaExec ;
t_queue * colaBlocked;
=======
t_queue * colaExec ;
t_queue * colaSuspReady;
>>>>>>> a58d04034acce37d7975d3a5dda24a0409d16e96
uint32_t pid = 1;
datos_para_planificador *datos_planificador; 
pthread_mutex_t MUTEX_COLA_READY;
pthread_mutex_t MUTEX_COLA_NEW;
pthread_mutex_t MUTEX_EXEC;
pthread_mutex_t MUTEX_LISTA_ENTRADAS_SALIDAS;
pthread_mutex_t MUTEX_LISTA_CPUS;
pthread_mutex_t MUTEX_PID;
pthread_mutex_t MUTEX_COLA_BLOCKED;
sem_t sem_nuevo_proceso;
sem_t sem_ready; //Indica que hay un proceso listo
sem_t sem_cpu_libre; //se activa cuando una CPU termina y queda disponible
t_list* lista_dispositivos_io;
t_list* lista_cpus;
t_list* lista_procesos_espera_entrada_salida;

void planificador_corto_plazo(){

 while (1) {
	//todo esto funciona con FIFO
        sem_wait(&sem_ready); 
        sem_wait(&sem_cpu_libre); //

        pcb* proceso = pop_cola_ready();
		
        cpu_datos* cpu = seleccionar_cpu_libre();

        enviar_paquete_proceso_cpu(cpu->dispatch, proceso->pid,proceso->pc);
        add_cola_exec(proceso);
		
        log_info(logger, "## (%d) Pasa de READY a EXEC", proceso->pid);
    }

}

cpu_datos* seleccionar_cpu_libre(){
	pthread_mutex_lock(&MUTEX_LISTA_CPUS);
    for (int i = 0; i < list_size(lista_cpus); i++) {
        cpu_datos* cpu = list_get(lista_cpus, i);
        if (cpu->estado == 'L') {
            cpu->estado = 'O';
            pthread_mutex_unlock(&MUTEX_LISTA_CPUS);
            return cpu;
        }
    }
    pthread_mutex_unlock(&MUTEX_LISTA_CPUS);
    return NULL; 
}




void planificador_largo_plazo(){

    if(strcmp(datos_planificador->algoritmo_largo_plazo, "FIFO") == 0){
        planificador_largo_plazo_fifo(datos_planificador->puerto_memoria,datos_planificador->ip_memoria);
    }
    else{
        //otro algoritmo todavia no implementado
    }
  
}




pcb* crear_pcb(uint32_t pid,char* nombre_archivo,uint32_t tamanio_bytes) {
    pcb* nuevo_pcb = malloc(sizeof(pcb));
    nuevo_pcb->pid = pid;
    nuevo_pcb->pc = 0;
    nuevo_pcb->listaMetricas = list_create();
	nuevo_pcb->tamanio_bytes = tamanio_bytes;
	nuevo_pcb->nombre_archivo = nombre_archivo;

    for (int i = 0; i < CANT_ESTADOS; i++) {
            metrica_estado_tiempo* metrica = malloc(sizeof(metrica_estado_tiempo));
            metrica->estado = strdup(ESTADOS_PROCESO[i]);
            metrica->cantidadDeVecesQueEstuvo = 0;
            metrica->milisegundos = 0;
            list_add(nuevo_pcb->listaMetricas, metrica);
        }

    return nuevo_pcb;
}




void iniciar_semaforos() {
    pthread_mutex_init(&MUTEX_COLA_READY, NULL);
    pthread_mutex_init(&MUTEX_COLA_NEW, NULL);
	pthread_mutex_init(&MUTEX_EXEC, NULL);
    pthread_mutex_init(&MUTEX_LISTA_ENTRADAS_SALIDAS,NULL);
    pthread_mutex_init(&MUTEX_LISTA_CPUS,NULL);
	pthread_mutex_init(&MUTEX_PID,NULL);
	pthread_mutex_init(&MUTEX_COLA_BLOCKED,NULL);
	sem_init(&sem_nuevo_proceso, 0, 0);
	sem_init(&sem_ready, 0, 0);
	sem_init(&sem_cpu_libre, 0, 0);
}

void finalizar_semaforos() {
    pthread_mutex_destroy(&MUTEX_COLA_READY);
    pthread_mutex_destroy(&MUTEX_COLA_NEW);
	pthread_mutex_destroy(&MUTEX_EXEC);
    pthread_mutex_destroy(&MUTEX_LISTA_ENTRADAS_SALIDAS);
    pthread_mutex_destroy(&MUTEX_LISTA_CPUS);
	pthread_mutex_destroy(&MUTEX_PID);
	pthread_mutex_destroy(&MUTEX_COLA_BLOCKED);
	sem_destroy(&sem_nuevo_proceso);
	sem_destroy(&sem_ready);
	sem_destroy(&sem_cpu_libre);
}


char* recibir_mensaje_desde_cliente_memoria_kernel(int socket_cliente)
{
	uint32_t size;
	char *buffer = recibir_buffer(&size, socket_cliente); //liberar
	return buffer;
}

char* validarConMemoria(char* nombreArchivo,uint32_t tamanioBytes,uint32_t pid,char* puerto_memoria,char* ip_memoria){

    int fd_conexion_memoria = crear_conexion(ip_memoria, puerto_memoria);

    enviar_paquete_proceso_memoria(fd_conexion_memoria,pid,nombreArchivo,tamanioBytes); 
    // recibir_mensaje_confirmacion_memoria();
    int codOperacion = recibir_operacion(fd_conexion_memoria);
    char* valor_retorno_memoria;
    if(codOperacion == MENSAJE){ 
    valor_retorno_memoria = recibir_mensaje_desde_cliente_memoria_kernel(fd_conexion_memoria);
    }


    close(fd_conexion_memoria);

    return valor_retorno_memoria;
}





void llenarDatosParaThread(t_datos_thread_servidor* datos,t_config* config,char* puerto,char* nombreServidor,char* tipoDePuerto)
{
    datos->config = config;
    datos->puerto = puerto;
    datos->nombreServidor = nombreServidor;
    datos->tipoDePuerto = tipoDePuerto;
}
//incrementa un el contador de estados
void incrementar_veces_en(pcb* pcb,int estado){
    metrica_estado_tiempo* elem = list_get(pcb->listaMetricas,estado);
    elem->cantidadDeVecesQueEstuvo +=1;
 }

void push_cola_new(pcb* pcb_proceso) {
    pthread_mutex_lock(&MUTEX_COLA_NEW); 
	incrementar_veces_en(pcb_proceso,0);
    queue_push(colaNew, pcb_proceso);
    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW",pcb_proceso->pid);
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
	incrementar_veces_en(pcb_proceso,1);
    queue_push(colaReady, pcb_proceso);
    pthread_mutex_unlock(&MUTEX_COLA_READY);
}

pcb* pop_cola_ready() {
    pthread_mutex_lock(&MUTEX_COLA_READY);
    pcb* p = queue_pop(colaReady);
    pthread_mutex_unlock(&MUTEX_COLA_READY);
    return p;
}


<<<<<<< HEAD
void add_cola_exec(pcb* pcb_proceso) {
    pthread_mutex_lock(&MUTEX_EXEC); 
    list_add(listaExec, pcb_proceso);
    pthread_mutex_unlock(&MUTEX_EXEC);
=======
void push_cola_exec(pcb* pcb_proceso) {
    pthread_mutex_lock(&MUTEX_COLA_EXEC); 
	incrementar_veces_en(pcb_proceso,2);
    queue_push(colaExec, pcb_proceso);
    pthread_mutex_unlock(&MUTEX_COLA_EXEC);
>>>>>>> a58d04034acce37d7975d3a5dda24a0409d16e96
}



void push_cola_blocked(pcb* pcb_proceso) {
    pthread_mutex_lock(&MUTEX_COLA_BLOCKED); 
    queue_push(colaBlocked, pcb_proceso);
    pthread_mutex_unlock(&MUTEX_COLA_BLOCKED);
}

void planificador_largo_plazo_fifo(char* puerto_memoria,char* ip_memoria){

   while(1)
   {
		sem_wait(&sem_nuevo_proceso); 
	
		pcb* pcb_proceso = pop_cola_new();
		
		char* memoriaConEspacio = validarConMemoria(pcb_proceso->nombre_archivo,pcb_proceso->tamanio_bytes,pcb_proceso->pid,puerto_memoria,ip_memoria);
		if(strcmp(memoriaConEspacio, "OK") == 0){ // si devuelve 0 es que no hay espacio entonces no entra al if
			// printf("Llego el OK\n");
			log_info(logger, "## (%d) Pasa de NEW a READY", pcb_proceso->pid);

			push_cola_ready(pcb_proceso);
			sem_post(&sem_ready); 
		}
		else{
			//en este else tengo que esperar finalizacion de otro proceso para poder 
			//meterlo en memoria
		}
		free(memoriaConEspacio);

   }
}


void enviar_paquete_proceso_memoria(int conexion,uint32_t pid, char* nombreArchivo,uint32_t tamanio_bytes)
{
	t_paquete *paquete = malloc(sizeof(t_paquete));

    uint32_t largo_nombre = strlen(nombreArchivo) + 1;

	paquete->codigo_operacion = PROCESO;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t)*3 + largo_nombre;  
	
//   op_code | size bufer | pid | strlen nombre_archivo | nombre_archivo | tamanio_bytes

    paquete->buffer->stream = malloc(paquete->buffer->size);

    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, &largo_nombre, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, nombreArchivo, largo_nombre);
    offset += largo_nombre;

    memcpy(paquete->buffer->stream + offset, &tamanio_bytes, sizeof(uint32_t));

	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
}

void enviar_paquete_proceso_cpu(int conexion,uint32_t pid,uint32_t pc){
	t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)PROCESO_A_EJECUTAR;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t)*2;

	paquete->buffer->stream = malloc(paquete->buffer->size);

//	op_code | size buffer | pid | pc

    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, &pc, sizeof(uint32_t));
	
	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
}


void atenderConexion_io(void* datosServidorSinTipo)
{
    t_datos_thread_servidor* datosServidor = (t_datos_thread_servidor *)datosServidorSinTipo; // Cast a t_datos_thread_servidor
    t_config *config = datosServidor->config;
    char *puerto = datosServidor->puerto;
    char *nombreServidor = datosServidor->nombreServidor;
    char *tipoDePuerto = datosServidor->tipoDePuerto; // "ESCUCHA_IO", "DISPATCH(CPU)", "INTERRUPT(CPU)"

    char *puerto_escucha = config_get_string_value(config, puerto);
    int server_fd = iniciar_servidor(puerto_escucha, nombreServidor);
    esperar_multiples_conexiones_io(server_fd, tipoDePuerto);
}


void atenderConexion_de_cpu(void* datosServidorSinTipo)
{
    t_datos_thread_servidor* datosServidor = (t_datos_thread_servidor *)datosServidorSinTipo; // Cast a t_datos_thread_servidor
    t_config *config = datosServidor->config;
    char *puerto = datosServidor->puerto;
    char *nombreServidor = datosServidor->nombreServidor;
    char *tipoDePuerto = datosServidor->tipoDePuerto; // "ESCUCHA_IO", "DISPATCH(CPU)", "INTERRUPT(CPU)"

    char *puerto_escucha = config_get_string_value(config, puerto);
    int server_fd = iniciar_servidor(puerto_escucha, nombreServidor);
    esperar_multiples_conexiones_cpu(server_fd, tipoDePuerto);
}

void esperar_multiples_conexiones_io(int server_fd, char *servidor)
{
	while (1)
	{
		pthread_t thread;
		int *fd_conexion_ptr = malloc(sizeof(int));
		if (!fd_conexion_ptr)
		{
			log_error(logger, "No se pudo reservar memoria para el nuevo cliente");
			continue;
		}

		*fd_conexion_ptr = accept(server_fd, NULL, NULL);
		if (*fd_conexion_ptr == -1)
		{
			log_error(logger, "Fallo al aceptar cliente");
			free(fd_conexion_ptr);
			continue;
		}

		log_info(logger, "Nuevo cliente \"%d\" conectado al servidor \"%s\"", *fd_conexion_ptr, servidor);

		datos_cliente_t *datos = malloc(sizeof(datos_cliente_t));
		datos->fd_conexion_ptr = fd_conexion_ptr;
		datos->servidor = servidor; // cuidado si es string local
		datos->path = NULL; // Inicializo en NULL, se puede cambiar luego

		pthread_create(&thread, NULL, atender_cliente_io, (void *)datos);
		pthread_detach(thread); // No necesitamos esperar a que termine el hilo
	}
}


void esperar_multiples_conexiones_cpu(int server_fd, char *servidor)
{
	while (1)
	{
		pthread_t thread;
		int *fd_conexion_ptr = malloc(sizeof(int));
		if (!fd_conexion_ptr)
		{
			log_error(logger, "No se pudo reservar memoria para el nuevo cliente");
			continue;
		}

		*fd_conexion_ptr = accept(server_fd, NULL, NULL);
		if (*fd_conexion_ptr == -1)
		{
			log_error(logger, "Fallo al aceptar cliente");
			free(fd_conexion_ptr);
			continue;
		}

		log_info(logger, "Nuevo cliente \"%d\" conectado al servidor \"%s\"", *fd_conexion_ptr, servidor);

		datos_cliente_t *datos = malloc(sizeof(datos_cliente_t));
		datos->fd_conexion_ptr = fd_conexion_ptr;
		datos->servidor = servidor; // cuidado si es string local
		datos->path = NULL; // Inicializo en NULL, se puede cambiar luego

		pthread_create(&thread, NULL, atender_cliente_cpu, (void *)datos);
		pthread_detach(thread); // No necesitamos esperar a que termine el hilo
	}
}

void *atender_cliente_io(void *datosSinTipo)
{
	datos_cliente_t *datos = (datos_cliente_t *)datosSinTipo;
	int fd_conexion = *(datos->fd_conexion_ptr);
	char *servidor = datos->servidor;
	char *pathInstrucciones = datos->path; // path de instrucciones (lo necesita memoria)
	// (*datos).fd_conexion_ptr == datos->fd_conexion_ptr   (RECORDANDO UN POCO LA SINTAXIS)
	
	free(datos->fd_conexion_ptr);
	free(datos); // Liberamos memoria reservada

	t_list *lista;

	while (1) //habria que agregar una condicion de salida para cortar el programa manualmente
	{
		uint32_t cod_op = recibir_operacion(fd_conexion);

		switch (cod_op)
		{
		case MENSAJE:
			recibir_mensaje(fd_conexion, servidor);
			char* mensaje = "Hola desde servidor";
			enviar_mensaje(mensaje,fd_conexion);										
			break;
		case HANDSHAKE_IO:
			//NOMBRE IO 

			dispositivo_io* d_io = recibir_io(fd_conexion);

            agregar_io(d_io);
            printf("se agrego algo ed io :\n");
		break;
		case -1:
			log_warning(logger, "Cliente desconectado: fd=%d", fd_conexion);
			close(fd_conexion); // Cerramos conexión
			return NULL;
		default:
			log_warning(logger, "Operación desconocida recibida del cliente: fd=%d", fd_conexion);
			break;
		}
	}

	return NULL;
}




void *atender_cliente_cpu(void *datosSinTipo)
{
	datos_cliente_t *datos = (datos_cliente_t *)datosSinTipo;
	int fd_conexion = *(datos->fd_conexion_ptr);
	char *servidor = datos->servidor;
	char *pathInstrucciones = datos->path; // path de instrucciones (lo necesita memoria)
	// (*datos).fd_conexion_ptr == datos->fd_conexion_ptr   (RECORDANDO UN POCO LA SINTAXIS)
	
	free(datos->fd_conexion_ptr);
	free(datos); // Liberamos memoria reservada

	t_list *lista;

	while (1) //habria que agregar una condicion de salida para cortar el programa manualmente
	{
		uint32_t cod_op = recibir_operacion(fd_conexion);

		switch (cod_op)
		{
		case MENSAJE:
			recibir_mensaje(fd_conexion, servidor);
			char* mensaje = "Hola desde servidor";
			enviar_mensaje(mensaje,fd_conexion);										
			break;
		case CPU:
		cpu_datos* cpu = recibir_cpu(fd_conexion);
		 
        pthread_mutex_lock(&MUTEX_LISTA_CPUS);
        cpu_datos* cpu_existente = buscar_cpu_por_id(cpu->identificador);

        if (cpu_existente == NULL) {
            // No estaba, la creamos y agregamos
            cpu_datos* nueva_cpu = malloc(sizeof(cpu_datos));
            nueva_cpu->identificador = strdup(cpu->identificador);
            nueva_cpu->dispatch = 0;
            nueva_cpu->interrupt = 0;
			nueva_cpu->estado = 'L';
            if (strcmp(servidor, "DISPATCH(CPU)") == 0)
                nueva_cpu->dispatch = fd_conexion;
            else
                nueva_cpu->interrupt = fd_conexion;

            list_add(lista_cpus, nueva_cpu);
			
			if (nueva_cpu->dispatch != 0 && nueva_cpu->interrupt != 0) {
				sem_post(&sem_cpu_libre); 
			}
        } else {
            // Ya existe, solo completamos el otro socket
            if (strcmp(servidor, "DISPATCH(CPU)") == 0)
                cpu_existente->dispatch = fd_conexion;
            else
                cpu_existente->interrupt = fd_conexion;

			if (cpu_existente->dispatch != 0 && cpu_existente->interrupt != 0) 
			{
        		sem_post(&sem_cpu_libre);
   			}
        }
        pthread_mutex_unlock(&MUTEX_LISTA_CPUS);
		log_info(logger, "CPU %s conectada por %s", cpu->identificador, servidor);

		break;
		case EXIT:
		//signal cpu liberada
		//recibo de cpu el pid y motivo(COD OP) 
		//debo enviarle a memoria el pid de que finalizo supongo que para "libere ese espacio"
		//debo recibir de memoria la confirmacion(de que ya libero lo que tenia de este proceso)	 
		//tengo que buscar el pcb con el pid en EXEC 
		//exit(pcb_a_finalizar);
		break;
		case IO:
<<<<<<< HEAD
			dispositivo_tiempo* dt = recibir_tiempo_dispositivo(fd_conexion);
			log_info(logger,"## %d - Solicitó syscall: IO",dt->pid);
			syscall_io(dt->dispositivo,dt->tiempo,dt->pid);


=======
			//dispositivo_tiempo* dt = recibir_tiempo_dispositivo(fd_conexion);
			//log_info(logger,"## %d finalizó IO y pasa a READY",dt->pid);
			//syscall_io(dt->tiempo,dt->dispositivo);
>>>>>>> a58d04034acce37d7975d3a5dda24a0409d16e96

			//bloquea , cpu un mensaje dispositivo | tiempo | pid
			//proceso bloquearlo
			//push a la cola de bloqueados 
			

		break;
		case INIT_PROC:
            //recibidos datos para realizar init_proc
            t_info_nuevo_proceso* proceso = recibir_nuevo_proceso(fd_conexion);
            log_info(logger,"## %d-Solicito syscall: INIT_PROC",proceso->pid);
            init_proc(proceso->nombre_archivo,proceso->tamanio_bytes_archivo);
			//el sem_post esta en init_proc
            enviar_mensaje("OK", fd_conexion);
			//falta la parte del cpu que reciba el ok y siga ejecutando el mismo proceso
		break;
		case -1:
			log_warning(logger, "Cliente desconectado: fd=%d", fd_conexion);
			close(fd_conexion); // Cerramos conexión
			return NULL;
		default:
			log_warning(logger, "Operación desconocida recibida del cliente: fd=%d", fd_conexion);
			break;
		}
	}

	return NULL;
}

void agregar_io(dispositivo_io* d_io){
    pthread_mutex_lock(&MUTEX_LISTA_ENTRADAS_SALIDAS);
    list_add(lista_dispositivos_io,d_io);
    pthread_mutex_unlock(&MUTEX_LISTA_ENTRADAS_SALIDAS);
}

dispositivo_io* recibir_io(int socket_cliente){

	dispositivo_io* d_io = malloc(sizeof(dispositivo_io)); //LIBERAR

	uint32_t size;

	char *buffer = recibir_buffer(&size, socket_cliente);
	d_io->dispositivo = buffer;
	d_io->fd_conexion = socket_cliente;
	d_io->estado = 'L';
	d_io->proceso_actual = 0;

	return d_io;
}


cpu_datos* recibir_cpu(int socket_cliente){

	cpu_datos* cpu = malloc(sizeof(cpu_datos)); //LIBERAR

	uint32_t size;

	char *buffer = recibir_buffer(&size, socket_cliente);
	cpu->identificador = buffer;
	cpu->interrupt = socket_cliente;
	cpu->dispatch= socket_cliente;

	return cpu;
}


cpu_datos* buscar_cpu_por_id(char* id_cpu) {
    for (int i = 0; i < list_size(lista_cpus); i++) {
        cpu_datos* cpu = list_get(lista_cpus, i);
        if (strcmp(cpu->identificador, id_cpu) == 0) {
            return cpu;
        }
    }
    return NULL;
}



uint32_t obtener_pid() {
    pthread_mutex_lock(&MUTEX_PID);
    uint32_t nuevo_pid = pid++;
    pthread_mutex_unlock(&MUTEX_PID);
    return nuevo_pid;
}



dispositivo_tiempo* recibir_tiempo_dispositivo(int fd_conexion){
	

	dispositivo_tiempo* dt = malloc(sizeof(dispositivo_tiempo)); //LIBERAR

	memcpy(&(dt->pid), buffer + desplazamiento, sizeof(uint32_t)); //recibo el pid
	desplazamiento += sizeof(uint32_t);
	memcpy(&(dt->tiempo), buffer + desplazamiento, sizeof(uint32_t)); 
	desplazamiento += sizeof(uint32_t);
	memcpy(&(dt->tamanio_nombre_dispositivo), buffer + desplazamiento, sizeof(uint32_t)); //recibo el tamanio del nombre del dispositivo
	desplazamiento += sizeof(uint32_t);	
	dt->dispositivo = malloc(dt->tamanio_nombre_dispositivo); //DEBO LIBERAR DESPUES <-------------------
	memcpy(dt->dispositivo, buffer + desplazamiento, dt->tamanio_nombre_dispositivo); //recibo el nombre del archivo
	desplazamiento += dt->tamanio_nombre_dispositivo;

	free(buffer);
	return dt;

}




void syscall_io(char* dispositivo,uint32_t tiempo,uint32_t pid){

      dispositivo_io* dispositivoIO = seleccionar_io_libre();

	  if(dispositivoIO == NULL){
		// COMO NO ENCONTRE NINGUN DISPOSITIVO SALGO
		//syscall_exit()
	  }
	  else{
		bloqueo_proceso(pid);
		log_info(logger,"## %d Pasa del estado EXEC al estado BLOCKED",pid);
		log_info(logger,"## %d - Bloqueado por IO: %s",pid,dispositivo);
		if(dispositivoIO->estado == 'L')
		{
			dispositivoIO->estado = 'O';
			enviar_tiempo_sleep_io(pid,tiempo,dispositivoIO->fd_conexion);
			dispositivoIO->proceso_actual = pid;
		}
		else{
			//aca como tengo la lista de cuales esperan mi proceso las entradas
			//aca creo un dato nuevo para guardar en esa estructura lista_procesos_espera_entrada_salida
			procesos_espera_entrada_salida* procesoEnEsperaNuevo = malloc(sizeof(procesos_espera_entrada_salida));
			
			list_add(lista_procesos_espera_entrada_salida,procesoEnEsperaNuevo); //liberar
		}
	  }
}






dispositivo_io* seleccionar_io_libre(){
	pthread_mutex_lock(&MUTEX_LISTA_ENTRADAS_SALIDAS);
    for (int i = 0; i < list_size(lista_dispositivos_io); i++) {
        dispositivo_io* io = list_get(lista_dispositivos_io, i);
        if (io->estado == 'L') {
            io->estado = 'O';
            pthread_mutex_unlock(&MUTEX_LISTA_CPUS);
            return io;
        }
		if(list_size(lista_dispositivos_io) == i){
			return io;
		}
    }
    pthread_mutex_unlock(&MUTEX_LISTA_CPUS);
    return NULL; 
}

void bloqueo_proceso(uint32_t pid){
	pcb* pcb_proceso = sacar_proceso_ejecutando(pid);
	//poner metrica
	push_cola_blocked(pcb_proceso);
}


pcb* sacar_proceso_ejecutando(uint32_t pid){

	bool coincide_pid(void* elemento) {
		return ((pcb*)elemento)->pid == pid;
	}

    pthread_mutex_lock(&MUTEX_EXEC);
    pcb* proceso = list_remove_by_condition(listaExec, coincide_pid);
    pthread_mutex_unlock(&MUTEX_EXEC);

	return proceso;
}



<<<<<<< HEAD
void enviar_tiempo_sleep_io(uint32_t pid,uint32_t tiempo,int fd_conexion){

t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)USAR_IO;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t)*2;

	paquete->buffer->stream = malloc(paquete->buffer->size);

//	op_code | size buffer | pid | tiempo

    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(paquete->buffer->stream + offset, &tiempo, sizeof(uint32_t));
	
	enviar_paquete(paquete, fd_conexion);
	eliminar_paquete(paquete);

}
=======
//}
>>>>>>> a58d04034acce37d7975d3a5dda24a0409d16e96
