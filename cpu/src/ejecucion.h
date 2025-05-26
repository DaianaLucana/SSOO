#ifndef EJECUCION_H
#define EJECUCION_H

#include <utils/hello.h>

<<<<<<< HEAD

void ejecutar_write(uint32_t direccion, char* datos, uint32_t pid);
void ejecutar_read(uint32_t direccion, uint32_t tamanio);
void ejecutar_goto(uint32_t valor,uint32_t* pc,uint32_t pid); 
void ejecutar_io(char* dispositivo, uint32_t tiempo,uint32_t pid, int dispatch);
void ejecutar_init_proc(char* archivo, uint32_t tamanio, int conexion_kernel,uint32_t pid);
=======
void ejecutar_write(uint32_t pid, uint32_t direccion, char* datos, int conexion_memoria);
void ejecutar_read(uint32_t pid, uint32_t direccion, uint32_t tamanio, int conexion_memoria);
void ejecutar_goto(uint32_t valor);
void ejecutar_io(char* dispositivo, uint32_t tiempo);
void ejecutar_init_proc(char* archivo, uint32_t tamanio);
>>>>>>> axel
void ejecutar_dump_memory();
void ejecutar_exit(int , uint32_t);

#endif
