#include "cpu.h"

int crear_conexion_segun(char* tipo, char* ip, char* puerto) {
    int conexion = crear_conexion(ip, puerto);
    if (conexion == -1) {
        log_error(logger, "No se pudo conectar al %s en %s:%s", tipo, ip, puerto);
        return EXIT_FAILURE;
    } else {
        log_info(logger, "Conexión establecida con %s en %s:%s", tipo, ip, puerto);
    }
    return conexion;
}

void enviar_paquete_proceso_kernel_segun(int conexion, uint32_t pid, uint32_t pc, uint32_t codOp) {
    t_paquete *paquete = malloc(sizeof(t_paquete));
    
    paquete->codigo_operacion = codOp;
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = sizeof(uint32_t) * 2; // pid y pc

    paquete->buffer->stream = malloc(paquete->buffer->size);

    // op_code | size buffer | pid | pc
    int offset = 0;
    memcpy(paquete->buffer->stream + offset, &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &pc, sizeof(uint32_t));

    enviar_paquete(paquete, conexion);
    eliminar_paquete(paquete);
}

bool check_interrupt(int conexion){
    /* uint32_t codOp = EN_ESPERA;

    // Verifica si hay una interrupcion en el puerto de interrupcion
    codOp = recibir_operacion(conexion);
    
    if(codOp == INTERRUPCION) {
        return true; // Si hay interrupcion, retorna true
    } */
    return false; // Si no hay interrupcion, retorna false
}