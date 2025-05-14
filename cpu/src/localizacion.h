#ifndef LOCALIZACION_H
#define LOCALIZACION_H

// Funciones para enviar y recibir valores

void enviarInt(int socket, int valor);

int recibirInt(int socket);

char* fetch(int fd_conexion, int pid, int pc);

#endif 