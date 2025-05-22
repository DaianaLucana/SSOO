#ifndef LIBERAR_RECURSOS_MEMORIA_H
#define LIBERAR_RECURSOS_MEMORIA_H
#include <utils/hello.h>
#include <auxiliaresMemoria.h>

void destruir_diccionario_instrucciones();
void liberar_instrucciones(char* key, t_list* instrucciones);

#endif