#include <auxiliaresMemoria.h>

void *atender_cliente(void *datosSinTipo)
{
	datos_cliente_t *datos = (datos_cliente_t *)datosSinTipo;
	int fd_conexion = *(datos->fd_conexion_ptr);
	char *servidor = datos->servidor;
	//char *pathInstrucciones; // Esto ya no es necesario, el path esta en configs->pathInstrucciones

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
			respuesta_operacion = guardar_proceso(info_proceso);

			enviar_mensaje(respuesta_operacion, fd_conexion); //Enviar mensaje de confirmación a Kernel, OK o ERROR
			
			//imprimir_diccionario_completo();
			//imprimir_estado_frames();

			if (strcmp(respuesta_operacion, "OK") == 0)
			log_info(logger, "## PID: %d - Proceso Creado - Tamaño: %d", info_proceso->pid, info_proceso->tamanio_bytes_archivo);

			free(info_proceso->nombre_archivo);
			free(info_proceso);
			break;
		case DESTRUCCION_PROCESO:
			//Recibo el pid del proceso a destruir
			uint32_t pid_entero = recibir_pid(fd_conexion);
			//Transformo el pid a string
			char* pid_str = string_itoa(pid_entero);
			//Destruyo el proceso y devuelvo "OK" o "ERROR"
			respuesta_operacion = destruirProceso(pid_str);	
			
			enviar_mensaje(respuesta_operacion, fd_conexion); //Enviar mensaje de confirmación a Kernel, OK o ERROR

			if (strcmp(respuesta_operacion, "OK") == 0)
				log_info(logger, "## PID: %s - Proceso Destruido", pid_str); //Despues se le agregaran las metricas
			
			free(pid_str); //libero el pid que recibi como string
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
		case SOLICITUD_DATOS_PAGINAS:
			recibir_mensaje(fd_conexion,servidor); //Solo para recibir el string, pero desecho los datos
			enviar_info_configs_a_mmu(fd_conexion);
			break;
		case PETICION_DUMP:
			uint32_t pid_dump = recibir_proceso_dump(fd_conexion);
			char* respuesta_dump = realizar_dump(pid_dump);
			//enviamos la respuesta de finalizacion
			enviar_mensaje(respuesta_dump,fd_conexion);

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
	uint32_t pid_entero = atoi(pid); // Convertir el pid de string a entero

    pthread_mutex_lock(&mutex_diccionario_instrucciones);

    if (!dictionary_has_key(dicc_pids_con_instrucciones, pid)) {
        pthread_mutex_unlock(&mutex_diccionario_instrucciones);
        log_warning(logger, "destruirProceso: PID '%s' no encontrado en diccionario.", pid);
        return "ERROR_PROCESO_NO_EXISTE";
    }

    t_value_proceso* value = dictionary_remove(dicc_pids_con_instrucciones, pid);
    pthread_mutex_unlock(&mutex_diccionario_instrucciones);

	// Liberar los frames físicos que usaba el proceso
    pthread_mutex_lock(&mutex_frames);
    liberar_frames_de_proceso(pid_entero);
    pthread_mutex_unlock(&mutex_frames);

	// Destruir toda la jerarquía de tablas de páginas de forma recursiva
    destruir_tablas_recursivamente(value->tabla_primer_nvl);
	
    list_destroy_and_destroy_elements(value->instrucciones, free);
	free(value->metricas);
	free(value); // Liberar el value_proceso

    return "OK";
}

char* realizar_dump(uint32_t pid_a_dump){
    log_info(logger,"## PID: %d - Memory Dump solicitado",pid_a_dump);

	char* timestamp = temporal_get_string_time("%d%m%y%H%M%S");
	char* path_dump_completo = string_from_format("%s/%d-%s.dmp", configs->dump_path, pid_a_dump, timestamp);

	FILE* archivo_dump = fopen(path_dump_completo, "wb");
    if (!archivo_dump) {
        log_error(logger, "No se pudo crear el archivo %s", path_dump_completo);
        free(path_dump_completo);
        return "ERROR";
    }

	//error memoria no asignada  
	//if(cantidad_paginas_pid == 0){
	//	return "Error_dump";
	//}
	//BUSCAR QUE OTROS CASOS DE ERROR PODRIA HABER	
    //en el modulo memoria no hay casos en los que se 

		//un mutex para recorrer la lista_frames ?
		pthread_mutex_lock(&mutex_frames);
		//recorremos los frames en busca del que tiene la pagina i del proceso
		for(int nro_frame = 0; nro_frame < list_size(lista_frames); nro_frame++){
			t_info_frame* aux_frame = list_get(lista_frames,nro_frame);
		
			//suponiendo que todos estan en memoria_usuario y no en swap
			if(aux_frame->pid_proceso==pid_a_dump){
                log_info(logger, "Frame %d: PID=%d", nro_frame, aux_frame->pid_proceso);

                
				//void* contenido = inicio_frame(nro_frame);
            //	fwrite(contenido, 1, configs->tamanio_pagina, archivo_dump);
                uint8_t* contenido = (uint8_t*)inicio_frame(nro_frame);
                for (int i = 0; i < configs->tamanio_pagina; i++) {
                fprintf(archivo_dump, "%02X ", contenido[i]);
                    }
                fprintf(archivo_dump, "\n");
			    }
 
		}
		pthread_mutex_unlock(&mutex_frames);
	


	fclose(archivo_dump);
	free(timestamp);
	free(path_dump_completo);

	return "FIN_DUMP";
}


//retorna un puntero al inicio del frame pasado por parametro indice_frame
void* inicio_frame(int indice_frame){
	//deberia poner mutex de memoria_usuario
    return (void*)(char*)memoria_usuario + (indice_frame * (configs->tamanio_pagina));
}

void liberar_frames_de_proceso(uint32_t pid) {
    void _liberar_si_pertenece(void* elemento) {
        t_info_frame* frame_info = (t_info_frame*) elemento;
        if (frame_info->pid_proceso == pid) { // Liberar solo los frames que pertenecen al PID
            frame_info->libre = true;
            frame_info->pid_proceso = -1;
            frame_info->nro_pagina = -1;
        }
    }
    list_iterate(lista_frames, _liberar_si_pertenece);
    log_info(logger, "Todos los frames del PID %d han sido liberados.", pid);
}

void destruir_tablas_recursivamente(t_tabla_de_pagina* tabla) {
    // Si la tabla es NULL (entrada no utilizada), no hacer nada.
    if (tabla == NULL) {
        return;
    }

    // Si no es la tabla del último nivel, sus entradas apuntan a otras tablas.
    if (tabla->nivel < configs->cant_niveles) {
        // Recorremos las entradas y llamamos recursivamente para destruir las tablas hijas.
        void _destruir_tabla_hija(void* elemento) {
            t_entrada* entrada = (t_entrada*) elemento;
            destruir_tablas_recursivamente(entrada->ptrTabla);
        }
        list_iterate(tabla->entradas, _destruir_tabla_hija);
    }
    
    // Destruir la lista de entradas de la tabla actual y la tabla en sí.
    // list_destroy_and_destroy_elements se encarga de liberar cada struct de entrada y la lista.
    list_destroy_and_destroy_elements(tabla->entradas, free);
    free(tabla);
}

char* buscar_instruccion(uint32_t pid, uint32_t pc){
	//Convierto el pid a string para usarlo como key en el diccionario
	char key_pid[11]; //como maximo el pid, en formato string, tiene 11 digitos
	sprintf(key_pid, "%d", pid); //paso el pid a string

	//Busco el pid en el diccionario
	pthread_mutex_lock(&mutex_diccionario_instrucciones);
	t_value_proceso* value = dictionary_get(dicc_pids_con_instrucciones, key_pid);
	pthread_mutex_unlock(&mutex_diccionario_instrucciones);

	if (pc >= list_size(value->instrucciones)) {
        return "INSTRUCCION_INVALIDA";
    }

	t_list* instrucciones = value->instrucciones;

	return list_get(instrucciones, pc); //retorna la instruccion en el indice indicado por pc
}

char* guardar_proceso(t_info_nuevo_proceso* info_proceso){
	//El proceso se guarda en un diccionario, donde la key es el pid y el value es un t_value_proceso

    //Convierto el pid a string
    char key_pid[11]; //como maximo el pid, en formato string, tiene 11 digitos
    sprintf(key_pid, "%d", info_proceso->pid); //paso el pid a string

    //Genero el path para obtener instrucciones
    char* path_completo = malloc(strlen(configs->pathInstrucciones) + strlen(info_proceso->nombre_archivo) + 1); //sumo uno para el "\0"
    sprintf(path_completo, "%s%s", configs->pathInstrucciones, info_proceso->nombre_archivo); //en path_completo concateno las dos cadenas (la del config y la del nombre del archivo)

    //Abro el archivo para leer las instrucciones
    FILE* archivo = fopen(path_completo, "r");
    if (!archivo) {
        log_error(logger, "No se pudo abrir el archivo %s", path_completo);
        free(path_completo);
        return "ERROR";
    }

	//Si el archivo se abrio correctamente, leo las instrucciones
    t_list* instrucciones = list_create(); 
	leer_lineas_archivo(archivo, instrucciones); //lee el archivo y guarda las lineas en la lista de instrucciones
    fclose(archivo);
	free(path_completo);
	
	// 2. Calcular páginas y verificar espacio
    int paginas_necesarias = (int)ceil((double)info_proceso->tamanio_bytes_archivo / configs->tamanio_pagina);

    pthread_mutex_lock(&mutex_frames);
	
    if (contar_frames_libres_en_lista() < paginas_necesarias) {
		pthread_mutex_unlock(&mutex_frames);
		log_error(logger, "No hay suficientes frames libres para el proceso %d. Necesarios: %d, Libres: %d", 
				info_proceso->pid, paginas_necesarias, contar_frames_libres_en_lista());
		list_destroy_and_destroy_elements(instrucciones, free);
		return "ERROR_NO_HAY_ESPACIO";
	}
	
    // Crear estructuras administrativas y asignar frames
	t_value_proceso* value_proceso = llenar_contenido_proceso(info_proceso, instrucciones);
	asignar_frames_al_proceso(value_proceso, paginas_necesarias, info_proceso->pid);

	pthread_mutex_unlock(&mutex_frames);

    //Guardo en diccionario
	pthread_mutex_lock(&mutex_diccionario_instrucciones);
    dictionary_put(dicc_pids_con_instrucciones, key_pid, value_proceso);
	pthread_mutex_unlock(&mutex_diccionario_instrucciones);

    log_info(logger, "Se guardo el proceso %d en la memoria", info_proceso->pid);

    return "OK";
}

t_value_proceso* llenar_contenido_proceso(t_info_nuevo_proceso* info_proceso, t_list* instrucciones) {
	//Creo Value del diccionario, que es un t_value_proceso
	t_value_proceso* value_proceso = malloc(sizeof(t_value_proceso)); //LIBERAR MEMORIA DESPUES <-----------------
	
	//Meto tamanio del proceso e instrucciones en el value_proceso
	value_proceso->tamanio_proceso = info_proceso->tamanio_bytes_archivo;
	value_proceso->instrucciones = instrucciones;

	// Inicialmente creo solo la tabla de nivel 1, y las de los siguientes niveles se crean dinamicamente al hacer write?
	t_tabla_de_pagina* tabla_nvl_1 = crear_tabla_de_nivel(1);
	value_proceso->tabla_primer_nvl = tabla_nvl_1; //asigno la tabla de nivel 1 al value_proceso

	//Metricas del proceso
	value_proceso->metricas = malloc(sizeof(t_metricas_proceso)); //LIBERAR MEMORIA DESPUES <-----------------
	memset(value_proceso->metricas, 0, sizeof(t_metricas_proceso)); // Iguala cada metrica a 0

	return value_proceso;
}

// Asigna la cantidad de frames necesarios a un proceso, creando todas las tablas de página por adelantado.
void asignar_frames_al_proceso(t_value_proceso* value_proceso, int paginas_necesarias, int pid_proceso) {
    
	int cant_tablas_L3 = (int)ceil((double)paginas_necesarias / configs->entradas_por_tabla);
	int cant_tablas_L2 = (int)ceil((double)cant_tablas_L3 / configs->entradas_por_tabla);

	//Crear todas las tablas necesarias por adelantado ---
	t_list* tablas_L3 = list_create();
	for (int i = 0; i < cant_tablas_L3; i++) {
		list_add(tablas_L3, crear_tabla_de_nivel(3));
	}

	t_list* tablas_L2 = list_create();
	for (int i = 0; i < cant_tablas_L2; i++) {
		list_add(tablas_L2, crear_tabla_de_nivel(2));
	}

    // La tabla de nivel 1 ya fue creada en `llenar_contenido_proceso`.
    t_tabla_de_pagina* tabla_L1 = value_proceso->tabla_primer_nvl;

	// Enlazar las tablas entre si
	// Enlazar Tabla L1 con las Tablas L2
	for (int i = 0; i < cant_tablas_L2; i++) {
		t_entrada* entrada_L1 = list_get(tabla_L1->entradas, i);
		t_tabla_de_pagina* tabla_L2_a_enlazar = list_get(tablas_L2, i);
		entrada_L1->ptrTabla = tabla_L2_a_enlazar;
	}

	// Enlazar las Tablas L2 con las Tablas L3
	for (int i = 0; i < cant_tablas_L3; i++) {
		//se obtiene la tabla de nivel 2 (de la lista creada) y la entrada correspondiente
		int indice_tabla_L2 = i / configs->entradas_por_tabla; // Ej: 0/3 1/3
		int indice_entrada_L2 = i % configs->entradas_por_tabla;
		
		t_tabla_de_pagina* tabla_L2_origen = list_get(tablas_L2, indice_tabla_L2);
		t_entrada* entrada_L2 = list_get(tabla_L2_origen->entradas, indice_entrada_L2);
		
		// Se hace que la entrada de la tabla L2 apunte a la tabla L3 correspondiente
		t_tabla_de_pagina* tabla_L3_a_enlazar = list_get(tablas_L3, i);
		entrada_L2->ptrTabla = tabla_L3_a_enlazar;
	}

	// Asignar los frames a las entradas de las tablas de Nivel 3
	for (int i = 0; i < paginas_necesarias; i++) {
		int indice_tabla_L3 = i / configs->entradas_por_tabla;
		int indice_entrada_L3 = i % configs->entradas_por_tabla;

		// Se hace que la entrada de la tabla L3 apunte al frame correspondiente
		t_tabla_de_pagina* tabla_L3_final = list_get(tablas_L3, indice_tabla_L3);
		t_entrada_ult_tabla* entrada_final = list_get(tabla_L3_final->entradas, indice_entrada_L3);

		int frame_libre = encontrar_y_asignar_primer_frame_libre(pid_proceso, i);

		if (frame_libre == -1) {
            log_error(logger, "Error inesperado: no se encontró frame libre a pesar del chequeo inicial.");
            //logica para eliminar tablas creadas y liberar memoria
            exit(EXIT_FAILURE); // O una forma más controlada de terminar.
        }

		entrada_final->nroFrame = frame_libre;
	}

    // Las listas temporales ya no son necesarias, pero NO destruir su contenido,
    // porque ahora las tablas están enlazadas desde la tabla nvl 1 del proceso.
    list_destroy(tablas_L2);
    list_destroy(tablas_L3);
}

int encontrar_y_asignar_primer_frame_libre(uint32_t pid, uint32_t nro_pagina) {
    for (int i = 0; i < list_size(lista_frames); i++) {
        t_info_frame* frame_info = list_get(lista_frames, i);
        if (frame_info->libre) {
            frame_info->libre = false;
            frame_info->pid_proceso = pid;
            frame_info->nro_pagina = nro_pagina;
            log_info(logger, "Frame %d asignado al PID: %d, Página: %d.", i, pid, nro_pagina);
            return i; // Retorna el índice del frame, que es su número
        }
    }
    return -1; // No hay frames libres
}

uint32_t contar_frames_libres_en_lista() {
    uint32_t contador = 0;
    
    // Función closure para verificar si un frame está libre
    bool esta_libre(void* elemento) {
        t_info_frame* frame = (t_info_frame*) elemento;
        return frame->libre;
    }

    contador = list_count_satisfying(lista_frames, esta_libre);
    
    return contador;
}

t_tabla_de_pagina* crear_tabla_de_nivel(uint32_t nivelTabla) {
	t_tabla_de_pagina* tabla = malloc(sizeof(t_tabla_de_pagina)); //LIBERAR MEMORIA DESPUES <-----------------
	tabla->nivel = nivelTabla; //asigno el nivel de la tabla
	tabla->entradas = list_create(); //creo la lista de entradas de la tabla

	//Creo las entradas de la tabla
	if(nivelTabla!=configs->cant_niveles){ //CANT DE NIVELES es 3 en el caso este
		for (int i = 0; i < configs->entradas_por_tabla; i++) { //CANT_ENTRADAS es 4
			t_entrada* entrada = malloc(sizeof(t_entrada)); //LIBERAR MEMORIA DESPUES <-----------------
			entrada->ptrTabla = NULL;
			list_add(tabla->entradas, entrada);
		}
	}
	else { //CANT DE NIVELES es 3
		for (int i = 0; i < configs->entradas_por_tabla; i++) { //CANT_ENTRADAS es 4
			t_entrada_ult_tabla* entrada = malloc(sizeof(t_entrada_ult_tabla)); //LIBERAR MEMORIA DESPUES <-----------------
			entrada->nroFrame = -1; // -1 indica que el frame no está asignado
			list_add(tabla->entradas, entrada);
		}
	}

	return tabla; 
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

//recibe el pid del proceso a hacer dump
uint32_t recibir_proceso_dump(int conexion_kernel){

	uint32_t* pid_proceso = malloc(sizeof(uint32_t));
	uint32_t size;

	void *buffer = recibir_buffer(&size, conexion_kernel);

	memcpy(pid_proceso, buffer, sizeof(uint32_t)); //recibo el pid
    uint32_t pid = *pid_proceso;

    free(pid_proceso); 
    return pid;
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

void enviar_info_configs_a_mmu(int conexion) {
    t_paquete *paquete = malloc(sizeof(t_paquete));
    
    paquete->codigo_operacion = SOLICITUD_DATOS_PAGINAS;
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = sizeof(uint32_t) * 3; 

    paquete->buffer->stream = malloc(paquete->buffer->size);

    int offset = 0;
    memcpy(paquete->buffer->stream + offset, &(configs->cant_niveles), sizeof(uint32_t));

    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &(configs->entradas_por_tabla), sizeof(uint32_t));

	offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &(configs->tamanio_pagina), sizeof(uint32_t));

    enviar_paquete(paquete, conexion);
    eliminar_paquete(paquete);
}