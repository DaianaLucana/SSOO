#include <auxiliaresMemoria.h>

void *atender_cliente(void *datosSinTipo)
{
	datos_cliente_t *datos = (datos_cliente_t *)datosSinTipo;
	int fd_conexion = *(datos->fd_conexion_ptr);
	char *servidor = datos->servidor;
	char *pathInstrucciones = datos->path;


	// (*datos).fd_conexion_ptr == datos->fd_conexion_ptr   (RECORDANDO UN POCO LA SINTAXIS)
	
	free(datos->fd_conexion_ptr);
	free(datos); // Liberamos memoria reservada
	char* respuesta_operacion = NULL; // Para mensajes como "OK", "ERROR"

	while (1) //habria que agregar una condicion de salida para cortar el programa manualmente
	{
		uint32_t cod_op = recibir_operacion(fd_conexion);

		switch (cod_op)
		{
		case MENSAJE:
			recibir_mensaje(fd_conexion, servidor);
			char* mensaje = "Hola desde Memoria";
			enviar_mensaje(mensaje,fd_conexion);									
			break;
		case PROCESO:
			t_info_nuevo_proceso* info_proceso = recibir_nuevo_proceso(fd_conexion); //leer descripcion en recibir_nuevo_proceso

			// "guardar_proceso" retorna "OK" o "ERROR", por eso esta dentro de enviar_mensaje, para mas info ver definicion
			respuesta_operacion = guardar_proceso(info_proceso,pathInstrucciones);

			//imprimir_diccionario_instrucciones(dicc_pids_con_instrucciones); //para ver que se guardo el proceso correctamente

			enviar_mensaje(respuesta_operacion, fd_conexion); //Enviar mensaje de confirmación a Kernel, OK o ERROR
			
			if (strcmp(respuesta_operacion, "OK") == 0)
			log_info(logger, "## PID: %d - Proceso Creado - Tamaño: %d", info_proceso->pid, info_proceso->tamanio_bytes_archivo);

			free(info_proceso->nombre_archivo);
			free(info_proceso);
			break;
		case DESTRUCCION_PROCESO:
			//Recibo el pid del proceso a destruir
			uint32_t pid_entero = recibir_pid(fd_conexion);
			//Transformo el pid a string
			char* pid = string_itoa(pid_entero);
			//Destruyo el proceso y devuelvo "OK" o "ERROR"
			respuesta_operacion = destruirProceso(pid);
			
			
			enviar_mensaje(respuesta_operacion, fd_conexion); //Enviar mensaje de confirmación a Kernel, OK o ERROR

			if (strcmp(respuesta_operacion, "OK") == 0)
				log_info(logger, "## PID: %s - Proceso Destruido", pid); //Despues se le agregaran las metricas
			
			free(pid); //libero el pid que recibi como string
			break;
        case PETICION_INSTRUCCION:
            t_peticion_instruccion* info_instruccion = recibir_peticion_instruccion(fd_conexion); //recibo PID y PC del CPU
			
			//buscar_instruccion busca la instruccion en el diccionario y la devuelve como char*
			char* instr_a_enviar = buscar_instruccion(info_instruccion->pid, info_instruccion->pc); //busco la instruccion en el diccionario 
			
            enviar_mensaje_codigo_operacion(instr_a_enviar, fd_conexion, LINEA_DE_INSTRUCCION); //Envia la instrucción leída al CPU

            log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s",info_instruccion->pid,info_instruccion->pc,instr_a_enviar);

			free(info_instruccion);
            break;
		case PETICION_LECTURA:
			//Ante un pedido de lectura, devolver el valor que se encuentra en la posición pedida. (osea recibo direccion fisica)
			//char* direccion = recibir_buffer(fd_conexion); //recibo la direccion fisica como string
			//char* instruccion = buscar_instruccion_con_direccion(direccion); //busco la instruccion en la direccion fisica del void
			recibir_instruccion_lectura(fd_conexion);

			enviar_mensaje("001", fd_conexion); //Envia la instrucción leída al CPU
			break;
		case PETICION_ESCRITURA:
			/*Ante un pedido de escritura, escribir lo indicado en la posición pedida. En caso satisfactorio se responderá un mensaje de "OK".*/
			recibir_instruccion_escritura(fd_conexion); //Recibe la instrucción a agregar

			enviar_mensaje("OK", fd_conexion); //Envia la instrucción leída al CPU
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


char* destruirProceso(char* pid) { // pid es la clave (string) del cliente

    pthread_mutex_lock(&mutex_diccionario_instrucciones);

    if (!dictionary_has_key(dicc_pids_con_instrucciones, pid)) {
        pthread_mutex_unlock(&mutex_diccionario_instrucciones);
        log_warning(logger, "destruirProceso: PID '%s' no encontrado en diccionario.", pid);
        return "ERROR_PROCESO_NO_EXISTE";
    }

    t_value_proceso* value = dictionary_remove(dicc_pids_con_instrucciones, pid);
    pthread_mutex_unlock(&mutex_diccionario_instrucciones);

	t_list* lista_instrucciones_a_liberar = value->instrucciones;
	//falta destruir tabla_primer_nvl Y TODAS las de los demas niveles
	
	free(value->metricas); // Liberar las metricas del proceso
    list_destroy_and_destroy_elements(lista_instrucciones_a_liberar, free);

    return "OK";
}

char* buscar_instruccion(uint32_t pid, uint32_t pc){
	//Convierto el pid a string para usarlo como key en el diccionario
	char key_pid[11]; //como maximo el pid, en formato string, tiene 11 digitos
	sprintf(key_pid, "%d", pid); //paso el pid a string

	//Busco el pid en el diccionario
	pthread_mutex_lock(&mutex_diccionario_instrucciones);
	t_value_proceso* value = dictionary_get(dicc_pids_con_instrucciones, key_pid);
	pthread_mutex_unlock(&mutex_diccionario_instrucciones);

	t_list* instrucciones = value->instrucciones;

	return list_get(instrucciones, pc); //retorna la instruccion en el indice indicado por pc
}

char* guardar_proceso(t_info_nuevo_proceso* info_proceso,char* pathInstrucciones){
	//El proceso se guarda en un diccionario, donde la key es el pid y el value es un t_value_proceso

    //Convierto el pid a string
    char key_pid[11]; //como maximo el pid, en formato string, tiene 11 digitos
    sprintf(key_pid, "%d", info_proceso->pid); //paso el pid a string

    //Genero el path para obtener instrucciones
    char* path_completo = malloc(strlen(pathInstrucciones) + strlen(info_proceso->nombre_archivo) + 1); //sumo uno para el "\0"
    sprintf(path_completo, "%s%s", pathInstrucciones, info_proceso->nombre_archivo); //en path_completo concateno las dos cadenas (la del config y la del nombre del archivo)

    //Abro el archivo para leer las instrucciones
    FILE* archivo = fopen(path_completo, "r");
    if (!archivo) {
        log_error(logger, "No se pudo abrir el archivo %s", path_completo);
        free(path_completo);
        return "ERROR";
    }

	int paginas_necesarias_proceso = ceil(info_proceso->tamanio_bytes_archivo / configs->tamanio_pagina);
	//Si no tengo frames disponibles, no puedo guardar el proceso
	if (contar_bits_libres_bitarray() < paginas_necesarias_proceso) {
		fclose(archivo);
		free(path_completo);
		log_error(logger, "No hay suficientes frames libres para el proceso %d", info_proceso->pid);
		return "ERROR";
	}

	//Si el archivo se abrio correctamente, leo las instrucciones
	
	//guardo las instrucciones en una lista
    t_list* instrucciones = list_create(); 
	leer_lineas_archivo(archivo, instrucciones); //lee el archivo y guarda las lineas en la lista de instrucciones
    fclose(archivo);
	
	t_value_proceso* value_proceso = llenar_contenido_proceso(info_proceso, instrucciones); //IMPLEMENTAR ESTO

    //Agrego el pid y la lista de instrucciones al diccionario
	pthread_mutex_lock(&mutex_diccionario_instrucciones);
    dictionary_put(dicc_pids_con_instrucciones, key_pid, value_proceso);
	pthread_mutex_unlock(&mutex_diccionario_instrucciones);
    //strdup transforma char[] a char*. DEBO LIBERAR MEMORIA DESPUES <-----------------------------------------

	/*//Para chequear que anda la destruccion de un proceso, agrego un segundo proceso
	t_list* instrucciones2 = list_create();
	instrucciones2 = list_duplicate(instrucciones);
	dictionary_put(dicc_pids_con_instrucciones, "2", instrucciones2);
	imprimir_diccionario_instrucciones(dicc_pids_con_instrucciones);
	destruirProceso("1");
	imprimir_diccionario_instrucciones(dicc_pids_con_instrucciones);
	*/

    free(path_completo);
    log_info(logger, "Se guardaron las instrucciones del proceso %d en el diccionario", info_proceso->pid);

    return "OK";
}

t_value_proceso* llenar_contenido_proceso(t_info_nuevo_proceso* info_proceso, t_list* instrucciones) {
	//Creo Value del diccionario, que es un t_value_proceso
	t_value_proceso* value_proceso = malloc(sizeof(t_value_proceso)); //LIBERAR MEMORIA DESPUES <-----------------
	
	//Tamanio del proceso
	value_proceso->tamanio_proceso = info_proceso->tamanio_bytes_archivo; //tamanio del proceso

	//Instrucciones del proceso
	value_proceso->instrucciones = instrucciones; //asigno la lista de instrucciones al value_proceso

	//Tabla de paginas del proceso
	t_tabla_de_pagina* tabla_nvl_1 = crear_tabla_de_nivel(value_proceso,1);
	t_tabla_de_pagina* tabla_nvl_2 = crear_tabla_de_nivel(value_proceso,2);
	t_tabla_de_pagina* tabla_nvl_3 = crear_tabla_de_nivel(value_proceso,3);

	value_proceso->tabla_primer_nvl = tabla_nvl_1; //asigno la tabla de nivel 1 al value_proceso
	t_entrada* entrada0tabla1 = list_get(tabla_nvl_1->entradas, 0); //asigno la tabla de nivel 2 a la tabla de nivel 1
	entrada0tabla1->ptrTabla = tabla_nvl_2;
	entrada0tabla1->validez = 1; 
	t_entrada* entrada0tabla2 = list_get(tabla_nvl_2->entradas, 0); //asigno la tabla de nivel 3 a la tabla de nivel 2
	entrada0tabla2->ptrTabla = tabla_nvl_3;
	entrada0tabla2->validez = 1;
	//MODIFICAR ESTO PARA QUE SEA DINAMICO

	//Asigno frame al proceso
	t_entrada_ult_tabla* entrada0tabla3 = list_get(tabla_nvl_3->entradas, 0);
	//entrada0tabla3->nroFrame = buscarFrameLibre(); //busco un frame libre para asignar a la entrada de la ultima tabla
	entrada0tabla3->validez = 1;
	
	//Metricas del proceso
	value_proceso->metricas = malloc(sizeof(t_metricas_proceso)); //LIBERAR MEMORIA DESPUES <----------------- 	
	value_proceso->metricas->cant_accesos_a_TTDPP = 0;
	value_proceso->metricas->cant_instruccs_solicitadas = 0;
	value_proceso->metricas->cant_bajadas_swap = 0;
	value_proceso->metricas->cant_subidas_memoria = 0;
	value_proceso->metricas->cant_lecturas_memoria = 0;
	value_proceso->metricas->cant_escrituras_memoria = 0;

	return value_proceso;
}

t_tabla_de_pagina* crear_tabla_de_nivel(t_value_proceso* value_proceso, uint32_t nivelTabla) {
	t_tabla_de_pagina* tabla = malloc(sizeof(t_tabla_de_pagina)); //LIBERAR MEMORIA DESPUES <-----------------
	tabla->nivel = nivelTabla; //asigno el nivel de la tabla
	tabla->entradas = list_create(); //creo la lista de entradas de la tabla

	//Creo las entradas de la tabla
	if(nivelTabla!=configs->cant_niveles){ //CANT DE NIVELES es 3
		for (int i = 0; i < configs->entradas_por_tabla; i++) { //MODIFICAR 4 CON EL VALOR DEL CONFIG DE CANT_ENTRADAS <-----------------
			t_entrada* entrada = malloc(sizeof(t_entrada)); //LIBERAR MEMORIA DESPUES <-----------------
			entrada->ptrTabla = NULL;
			entrada->validez = 0;
			list_add(tabla->entradas, entrada);
		}
	}
	if(nivelTabla==configs->cant_niveles){ //CANT DE NIVELES es 3
		for (int i = 0; i < configs->entradas_por_tabla; i++) { //MODIFICAR 4 CON EL VALOR DEL CONFIG DE CANT_ENTRADAS <-----------------
			t_entrada_ult_tabla* entrada = malloc(sizeof(t_entrada)); //LIBERAR MEMORIA DESPUES <-----------------
			entrada->nroFrame = 0;
			entrada->validez = 0; 
			list_add(tabla->entradas, entrada);
		}
	}

	return tabla; //retorno por valor, no es necesario liberar memoria porque ya se libero en el malloc	
}

uint32_t contar_bits_libres_bitarray() {
	uint32_t contador = 0;
	for (int i = 0; i < bitarray_get_max_bit(frames_libres); i++) {
		if (!bitarray_test_bit(frames_libres, i)) { //Si el bit es 0, es libre
			contador++;
		}
	}
	return contador;
}

void leer_lineas_archivo(FILE* archivo, t_list* instrucciones) {
	char* linea = NULL; //Para que getline asigne memoria para la linea que lee
    size_t len = 0; //tamanio buffer al q apunte linea

    while (getline(&linea, &len, archivo) != -1) { //getline lee linea (en la var linea) hasta el \n o devuelve -1(EOF).
        linea[strcspn(linea, "\n")] = '\0'; //eliminamos el \n al final de la linea (si existe)
        list_add(instrucciones, strdup(linea)); //strdup es necesario para guardar la cadena en espacio dinamico
    }
    free(linea);
}

void imprimir_diccionario_instrucciones(t_dictionary* diccionario) {
	// Creamos el iterador del diccionario
	void _mostrar_elemento(char* key, void* value) {
		printf("PID: %s\n", key);

		t_list* instrucciones = (t_list*) value;
		for (int i = 0; i < list_size(instrucciones); i++) {
			char* instruccion = list_get(instrucciones, i);
			printf("    Instrucción %d: %s\n", i + 1, instruccion);
		}
	}

	pthread_mutex_lock(&mutex_diccionario_instrucciones);
    dictionary_iterator(diccionario, _mostrar_elemento);
    pthread_mutex_unlock(&mutex_diccionario_instrucciones);
}	

t_peticion_instruccion* recibir_peticion_instruccion(int socket_cliente){
    t_peticion_instruccion* info_peticion_instruccion = malloc(sizeof(t_peticion_instruccion)); //LIBERAR MEMORIA DESPUES <-----------------
	uint32_t size;
	void *buffer = recibir_buffer(&size, socket_cliente);

    uint32_t desplazamiento = 0;
	desplazamiento = des_serializar_buffer_peticion_instruccion(buffer, size, info_peticion_instruccion); //meto en el ultimo argumento todo

    if(desplazamiento != size){
		log_error(logger, "Error al recibir el proceso, tamanios no coinciden");
		free(buffer);
		free(info_peticion_instruccion);
		return NULL;
	}

    free(buffer);
	return info_peticion_instruccion;
}

uint32_t des_serializar_buffer_peticion_instruccion(void* buffer, uint32_t size, t_peticion_instruccion* info_peticion_instruccion)
{
    uint32_t desplazamiento = 0;
    memcpy(&(info_peticion_instruccion->pid), buffer + desplazamiento, sizeof(uint32_t)); //recibo el pid
    desplazamiento += sizeof(uint32_t);
    memcpy(&(info_peticion_instruccion->pc), buffer + desplazamiento, sizeof(uint32_t)); //recibo el pc
    desplazamiento += sizeof(uint32_t);

    return desplazamiento; //devuelvo el desplazamiento para saber si se recibio todo el buffer (comparando con el size)
}

void recibir_instruccion_escritura(int socket_cliente) {
	uint32_t direccion;
	uint32_t size;
	uint32_t size_cadena;

    void *buffer = recibir_buffer(&size, socket_cliente);

    int desplazamiento = 0;
    memcpy(&direccion, buffer + desplazamiento, sizeof(uint32_t)); //recibo la direccion

    desplazamiento += sizeof(uint32_t);
    memcpy(&size_cadena, buffer + desplazamiento, sizeof(uint32_t)); //recibo el tamanio de la cadena

	char* datos = malloc(size_cadena);
	desplazamiento += sizeof(uint32_t);
	memcpy(datos, buffer + desplazamiento, size_cadena); //recibo la cadena de datos

    free(buffer);
	free(datos); // Lo libera porque no hace nada
}

void recibir_instruccion_lectura(int socket_cliente) {
	uint32_t direccion;
	uint32_t tamanio;
	uint32_t size;

	void *buffer = recibir_buffer(&size, socket_cliente);

	int desplazamiento = 0;
	memcpy(&direccion, buffer + desplazamiento, sizeof(uint32_t)); //recibo la direccion
	
	desplazamiento += sizeof(uint32_t);
	memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t)); //recibo el tamanio

	free(buffer);
	// No se hace nada con la direccion y el tamanio, solo se reciben
}