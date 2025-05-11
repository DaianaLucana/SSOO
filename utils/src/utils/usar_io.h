#include "utils/serializacion.h"

t_buffer* usar_io_serializar(t_usar_io* usar_io);
t_usar_io *usar_io_deserializar(t_buffer *buffer);
t_usar_io* recibir_usar_io(int conexion);
void comenzar_uso(t_usar_io datos);
void finalizar_uso(t_usar_io datos,int conexion);
