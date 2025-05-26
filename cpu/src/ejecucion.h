#ifndef EJECUCION_H
#define EJECUCION_H

#include <utils/hello.h>


void ejecutar_write(uint32_t direccion, char* datos);
void ejecutar_read(uint32_t direccion, uint32_t tamanio);
void ejecutar_goto(uint32_t ,uint32_t* ,uint32_t);
void ejecutar_io(char* dispositivo, uint32_t tiempo,uint32_t pid,int dispatch);
void ejecutar_dump_memory();
void ejecutar_exit();

#endif
