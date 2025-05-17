#include "serializacion.h"

void crear_buffer(t_paquete *paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

t_paquete *crear_paquete(void)
{
	t_paquete *paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}

//la variable valor se refiere al texto que vamos a agregar a paquete
void agregar_a_paquete(t_paquete *paquete, void *valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
}

void enviar_paquete(t_paquete *paquete, int socket_cliente)
{
	int bytes = paquete->buffer->size + 2 * sizeof(int);
	void *a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}

void eliminar_paquete(t_paquete *paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}


// esta funcion solo envia texto leido por consola
void paquete(int conexion)
{
	char *leido;
	t_paquete *paquete = crear_paquete();

	// Leemos y agregamos las lineas al paquete
	leido = readline("> ");
	while (strcmp(leido, "\0") != 0)
	{ // o strcmp(leido, "") != 0
		agregar_a_paquete(paquete, leido, strlen(leido) + 1);
		free(leido);
		leido = readline("> ");
	}

	free(leido);
	enviar_paquete(paquete, conexion);
	eliminar_paquete(paquete);
}

//Solo envia texto declarado en una variable
void enviar_mensaje(char *mensaje, int socket_cliente)
{
	t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2 * sizeof(int);

	void *a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);
}

t_list *recibir_paquete(int socket_cliente)
{
	int size;
	int desplazamiento = 0;
	void *buffer;
	t_list *valores = list_create();
	int tamanio;

	buffer = recibir_buffer(&size, socket_cliente);
	while (desplazamiento < size)
	{
		memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
		desplazamiento += sizeof(int);
		char *valor = malloc(tamanio);
		memcpy(valor, buffer + desplazamiento, tamanio);
		desplazamiento += tamanio;
		list_add(valores, valor);
	}
	free(buffer);
	return valores;
}

void *serializar_paquete(t_paquete *paquete, int bytes)
{
	void *magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento += sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento += sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento += paquete->buffer->size;

	return magic;
}

// mejoracion de serializacion
//esto va a estar en cada modulo segun sus operaciones
//kernel a io
// void enviar_operacion(int codigo_op,void* dato_a_enviar,int conexion)
// serializar usar_io(mete los datos de las estructuras a un buffer)
// empaquetar()
//enviar paquete()
//
// donde se serializa segun el tipo de dato a enviar 
// se empaqueta y se envia el paquete


//**SERIALIZAR**
//crea un bufer listo para llenar segun un tipo de dato
t_buffer* crear_buffer_segun(int tamanio_a_enviar)
{
    t_buffer* buffer = malloc(sizeof(t_buffer));

    buffer->size = tamanio_a_enviar;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);
    return buffer;

}
void aniadir_int_a_buffer(t_buffer* buffer,int dato){

    memcpy(buffer->stream + buffer->offset, &dato, sizeof(int));
    buffer->offset += sizeof(int);
}


//calcula el tamanio del payload segun el dato que es
//es mejor que este en el tad de la operacion int tamanio_a_enviar(void* dato_a_enviar)

//empaquetar lo que hace es meter en a_enviar  el header con el payload
//el header es el codigo_op y el payload es todo el contenido del buffer 
void empaquetar_y_enviar(int codigo_op,t_buffer* buffer,int un_socket){
    t_paquete* paquete = malloc(sizeof(t_paquete));

    paquete->codigo_operacion = codigo_op; // Podemos usar una constante por operación
    paquete->buffer = buffer; // Nuestro buffer de antes.

    void* a_enviar = malloc(buffer->size + sizeof(int)*2);
    int offset = 0;

    memcpy(a_enviar + offset, &(paquete->codigo_operacion), sizeof(int));
    offset += sizeof(int);
    memcpy(a_enviar + offset, &(paquete->buffer->size), sizeof(int));
    offset += sizeof(int);
    memcpy(a_enviar + offset, paquete->buffer->stream, paquete->buffer->size);
    
	
	//enviamos el paquete
	send(un_socket, a_enviar, paquete->buffer->size +  sizeof(int)*2 ,0);

    // No nos olvidamos de liberar la memoria que ya no usaremos
    free(a_enviar);
	eliminar_paquete(paquete);

}



//**DESEREALIZAR**

t_buffer* leer_buffer(int un_socket) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->offset = 0;

    // Recibir tamaño del stream
    recv(un_socket, &(buffer->size), sizeof(int), 0);

    // Reservar memoria para el contenido
    buffer->stream = malloc(buffer->size);

    // Recibir el contenido
    recv(un_socket, buffer->stream, buffer->size, 0);

    return buffer;
}
// t_buffer* leer_buffer(int un_socket){
//     t_paquete* paquete = malloc(sizeof(t_paquete));
// 	t_buffer* buffer;
// 	buffer->offset=0;
//     paquete->buffer = malloc(sizeof(t_buffer));
//    // Después ya podemos recibir el buffer. Primero su tamaño seguido del contenido
//     recv(un_socket, &(paquete->buffer->size), sizeof(int), 0);
//     paquete->buffer->stream = malloc(paquete->buffer->size);
//     recv(un_socket, paquete->buffer->stream, paquete->buffer->size, 0);

// 	//guardamos el buffer para poder eliminar paquete
// 	buffer = paquete->buffer;
// 	eliminar_paquete(paquete);
// 	//retornamos el buffer listo para deserealizar
//     return buffer;
// }

int buffer_leer_int(t_buffer*buffer){
    int dato_int;
    // Deserializamos los campos que tenemos en el buffer
    memcpy(&dato_int, buffer->stream, sizeof(int));
    buffer->offset += sizeof(int);
    return dato_int;
}

void liberar_buffer(t_buffer* buff){
	free(buff->stream);
	free(buff);
}
//

void *recibir_buffer(int *size, int socket_cliente)
{
	void *buffer;

	recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
	buffer = malloc(*size);
	recv(socket_cliente, buffer, *size, MSG_WAITALL);

	return buffer;
}

