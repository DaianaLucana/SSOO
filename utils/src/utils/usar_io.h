#ifndef USAR_IO_H
#define USAR_IO_H
#include "serializacion.h"


typedef struct
{
	int pid;
	int tiempo;
}t_usar_io;


t_buffer* usar_io_serializar(t_usar_io* usar_io);
t_usar_io* usar_io_deserializar(t_buffer* buffer);
void liberar_usar_io(t_usar_io* datos);

#endif