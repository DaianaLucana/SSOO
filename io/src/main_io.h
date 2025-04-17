#ifndef MAIN_IO_H_
#define MAIN_IO_H_

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include "utils_io.h"
#include "utils/hello.h"


t_log* iniciar_logger(void);
t_config* iniciar_config(void);
void leer_consola(t_log*);
void paquete(int);
void terminar_programa(int, t_log*, t_config*);
void* atender_cliente(void* fd_conexion_void);
void iterator(char* value);

#endif /* MAIN_IO_H_ */