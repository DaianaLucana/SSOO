#ifndef IO_CONTROLADOR_H
#define IO_CONTROLADOR_H
#include "utils/hello.h"
//#include "utils/serializacion.h"
#include "utils/usar_io.h"

t_usar_io* recibir_usar_io(int conexion);
void comenzar_uso(t_usar_io* datos);
void finalizar_uso(t_usar_io* datos,int conexion);
void desconectar_io(int signal);
#endif