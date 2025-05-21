#include <auxiliaresMemoria.h>

void *atender_cliente(void *datosSinTipo)
{
	datos_cliente_t *datos = (datos_cliente_t *)datosSinTipo;
	int fd_conexion = *(datos->fd_conexion_ptr);
	char *servidor = datos->servidor;
	char *pathInstrucciones = datos->path; // path de instrucciones (lo necesita memoria)
	// (*datos).fd_conexion_ptr == datos->fd_conexion_ptr   (RECORDANDO UN POCO LA SINTAXIS)
	
	free(datos->fd_conexion_ptr);
	free(datos); // Liberamos memoria reservada


	while (1) //habria que agregar una condicion de salida para cortar el programa manualmente
	{
		uint32_t cod_op = recibir_operacion(fd_conexion);

		switch (cod_op)
		{
		case MENSAJE:
			recibir_mensaje(fd_conexion, servidor);
			char* mensaje = "Hola desdeservidor";
			enviar_mensaje(mensaje,fd_conexion);									
			break;
		case PROCESO:
			t_info_nuevo_proceso* info_proceso = recibir_nuevo_proceso(fd_conexion); //leer descripcion en recibir_nuevo_proceso
			log_info(logger, "Recibi un proceso de fd=%d", fd_conexion);

			// "guardar_proceso" retorna "OK" o "ERROR", por eso esta dentro de enviar_mensaje, para mas info ver definicion
			enviar_mensaje(guardar_proceso(info_proceso,pathInstrucciones), fd_conexion); //Enviar mensaje de confirmación a Kernel, OK o ERROR

			free(info_proceso->nombre_archivo);
			free(info_proceso);
			break;
        case PETICION_INSTRUCCION:
            t_peticion_instruccion* info_instruccion = recibir_peticion_instruccion(fd_conexion); //recibo PID y PC del CPU
			
			//buscar_instruccion busca la instruccion en el diccionario y la devuelve como char*
            enviar_mensaje(buscar_instruccion(info_instruccion->pid, info_instruccion->pc), fd_conexion);
            
			free(info_instruccion);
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

char* buscar_instruccion(uint32_t pid, uint32_t pc){
	//Convierto el pid a string para usarlo como key en el diccionario
	char key_pid[10]; //como maximo el pid, en formato string, tiene 10 digitos
	sprintf(key_pid, "%d", pid); //paso el pid a string

	//Busco el pid en el diccionario
	t_list* instrucciones = dictionary_get(dicc_pids_con_instrucciones, key_pid);

	//Busco la instruccion en la lista de instrucciones
	char* instruccion = list_get(instrucciones, pc);
	
	/* El tp no especifica como tratar este caso
	if(instruccion == NULL){
		log_error(logger, "No se encontro la instruccion para el PID %d y PC %d", pid, pc);
		return "ERROR";
	}
	*/

	return instruccion;
}

/* ???
void iterator(char *value)
{
	log_info(logger, "%s", value);
}
*/
t_info_nuevo_proceso *recibir_nuevo_proceso(int socket_cliente) 
{											
	/****************************************************************************************************************************
	Aca, en un principio, memoria va a recibir datos para crear un proceso, por eso se llama recibir_nuevo_proceso
	Solo espera su PID, nombre del archivo pseudocodigo y tamanio del archivo, pero para recibir el nombre, debo tener antes su tamanio...
	... entonces agrego esa variable de tipo "int" al TAD "t_info_nuevo_proceso". 
	
	Previamente en el while se recibió el cod_op, por lo que ya se que es un proceso
	Conclusion: X ahora pido TAMANIO DE BUFFER, luego PID, tamanio de nombre del archivo, luego nombre del archivo y luego el tamanio del archivo
	*****************************************************************************************************************************/
	t_info_nuevo_proceso* info_proceso = malloc(sizeof(t_info_nuevo_proceso)); //LIBERAR MEMORIA DESPUES <-----------------
	uint32_t size;
	void *buffer = recibir_buffer(&size, socket_cliente); //recibo el tamaño en size y el buffer en buffer

	//des_serializo el buffer que contiene el nuevo proceso
	uint32_t desplazamiento = 0;
	desplazamiento = des_serializar_buffer_nuevo_proceso(buffer, size, info_proceso);
	
	if(desplazamiento != size){
		log_error(logger, "Error al recibir el proceso, tamanios no coinciden");
		free(buffer);
		free(info_proceso->nombre_archivo);
		free(info_proceso);
		return NULL;
	}

	free(buffer);
	return info_proceso;
}

uint32_t des_serializar_buffer_nuevo_proceso(void* buffer, uint32_t size, t_info_nuevo_proceso* info_proceso)
{
	int desplazamiento = 0;
	memcpy(&(info_proceso->pid), buffer + desplazamiento, sizeof(uint32_t)); //recibo el pid
	desplazamiento += sizeof(uint32_t);
	memcpy(&(info_proceso->tamanio_nombre_archivo), buffer + desplazamiento, sizeof(uint32_t)); //recibo el tamanio del nombre del archivo
	desplazamiento += sizeof(uint32_t);
	info_proceso->nombre_archivo = malloc(info_proceso->tamanio_nombre_archivo); //DEBO LIBERAR DESPUES <-------------------
	memcpy(info_proceso->nombre_archivo, buffer + desplazamiento, info_proceso->tamanio_nombre_archivo); //recibo el nombre del archivo
	desplazamiento += info_proceso->tamanio_nombre_archivo;
	memcpy(&(info_proceso->tamanio_bytes_archivo), buffer + desplazamiento, sizeof(uint32_t)); //recibo el tamanio del archivo
	desplazamiento += sizeof(uint32_t);

	return desplazamiento; //devuelvo el desplazamiento para saber si se recibio todo el buffer (comparando con el size)
}

char* guardar_proceso(t_info_nuevo_proceso* info_proceso,char* pathInstrucciones){
    //Para guardar un proceso, guardo el pid y las instrucciones en el diccionario dicc_pids_con_instrucciones inicializado en memoria
	//{pid,listaInstrucciones}{pid,listaInstrucciones}{pid,listaInstrucciones}{pid,listaInstrucciones}

    //Convierto el pid a string para usarlo como key en el diccionario
    char key_pid[10]; //como maximo el pid, en formato string, tiene 10 digitos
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

    //Ahora que tengo el pid y el path, me falta la lista de instrucciones para guardarlas
    t_list* instrucciones = list_create(); //creo lista
    
    //Leo lineas
    char* linea = NULL; //Para que getline asigne memoria para la linea que lee
    size_t len = 0; //tamanio buffer al q apunte linea
    while (getline(&linea, &len, archivo) != -1) { //getline lee linea (en la var linea) hasta el \n o devuelve -1(EOF).
        linea[strcspn(linea, "\n")] = 0; //eliminamos el \n al final de la linea (si existe)
        list_add(instrucciones, strdup(linea)); //agregamos la linea a la lista de instrucciones
    }
    free(linea);
    fclose(archivo);
    
    /* Si en algun momento se necesita el tamanio de bytes del archivo, tal vez necesite hacer esto y guardar esto como valor en el diccionario
    instrucciones_y_tamanio_archivo_t* pid_instr = malloc(sizeof(instrucciones_y_tamanio_archivo_t));
    pid_instr->listaInstrucciones = instrucciones;
    pid_instr->tamanio_bytes = info_proceso->tamanio_bytes_archivo; //NO SE PARA QUE VOY A USAR ESTO, SUPONGO PARA MEMORIA DE USUARIO
    */

    //Agrego el pid y la lista de instrucciones al diccionario
    dictionary_put(dicc_pids_con_instrucciones, strdup(key_pid), instrucciones);
    //strdup transforma char[] a char*. DEBO LIBERAR MEMORIA DESPUES <-----------------------------------------

	//Para chequear que anda
	//imprimir_diccionario_instrucciones(dicc_pids_con_instrucciones);

    free(path_completo);
    log_info(logger, "Se guardaron las instrucciones del proceso %d en el diccionario", info_proceso->pid);

    return "OK";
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

	dictionary_iterator(diccionario, _mostrar_elemento);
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
