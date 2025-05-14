#include <stdio.h>
#include "localizacion.h"

// Para enviar int a traves de un socket -> no retorna nada
void enviarInt(int socket, int valor) {
    if (send(socket, &valor, sizeof(valor), 0) == -1) {
        perror("Ocurrio un error al enviar el entero");
        exit(1);
    }
}

// Para recibir int a traves de un socket -> retorna valor
int recibirInt(int socket) {
    int valor;
    if (recv(socket, &valor, sizeof(valor), 0) == -1) {
        perror("Ocurrio un error al recibir el entero");
        exit(1);
    }
    return valor;
}

char* fetch(int fd_conexion, int pid, int pc) {

    // Enviar solicitud a la memoria
    // El mensaje puede ser un codigo de operacion 
    enviar_mensaje("BUSCAR_INSTRUCCIONES", fd_conexion);
    enviarInt(fd_conexion, pid);
    enviarInt(fd_conexion, pc);

    // Recibir respuesta de la memoria
    char* instruccion = recibir_mensaje(fd_conexion);
    
    return instruccion;
}


