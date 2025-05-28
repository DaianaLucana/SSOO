#include "syscalls.h"

void syscall_init_proc(char*archivo, uint32_t tamanio_archivo){
    uint32_t pid_nuevo = obtener_pid();
    
    push_cola_new(crear_pcb(pid_nuevo,archivo,tamanio_archivo));
    sem_post(&sem_nuevo_proceso);
    
}

//libera el pcb del proceso con el pid recibido 
void syscall_exit(uint32_t pid){
    
    //cuando cpu lee la syscalls EXIT lo manda aca o cuando hay desconexion io o memoria da error en DUMP
    
    int conexion_memoria = crear_conexion(datos_planificador->ip_memoria, datos_planificador ->puerto_memoria);
    // 
    enviar_destruccion_proceso(pid,conexion_memoria);
    uint32_t codigo_operacion = recibir_operacion(conexion_memoria);
    char* respuesta;
    if(codigo_operacion == MENSAJE){
         uint32_t tamanio_buff;
         respuesta = recibir_buffer(&tamanio_buff,conexion_memoria);
    }
   
    if(strcmp(respuesta, "OK") == 0){
        pcb* pcb_a_finalizar = sacar_proceso_ejecutando(pid);
     //hago el log de metricas de estado 
        mostrar_metricas_finales(pcb_a_finalizar);
     //libero pcb del proceso recibido
        liberar_pcb(pcb_a_finalizar);

        if(	!list_is_empty (listaSuspReady)){
            //trato de que uno o mas  procesos puedan pasar de SUSP/READY A READY
            //planificador_medio_plazo();
        }else{
        //si SUSP/READY esta vacio paso uno o mas  de NEW a READY
            planificador_largo_plazo();
        }
    
    }

}
void mostrar_metricas_finales(pcb* pcb_finalizado){
    char* metricas = string_new ();
   
    for(int i = 0; i< CANT_ESTADOS; i++){
     metrica_estado_tiempo* aux_metricas = list_get(pcb_finalizado->listaMetricas, i);

     char* aux = string_from_format("%s %d %ld ,",
                                   aux_metricas->estado,
                                   aux_metricas->cantidadDeVecesQueEstuvo,
                                   aux_metricas->milisegundos);

     string_append(&metricas, aux);  

    free(aux);  
    }
    
    log_info(logger,"## (%d)- Metricas de estado: %s",pcb_finalizado->pid, metricas);
    free(metricas);
}
void destruir_metrica(void* metrica) {
    metrica_estado_tiempo* metrica_cas = (metrica_estado_tiempo*)metrica;
    free(metrica_cas->estado); //cada estado fue strdup
    free(metrica);  // Cada métrica fue malloc'd
}

void liberar_pcb(pcb* proceso_a_finalizar){
    
    if (proceso_a_finalizar == NULL) return;

    // Liberar cada métrica de la lista y luego la lista misma
    if (proceso_a_finalizar->listaMetricas != NULL) {
        list_destroy_and_destroy_elements(proceso_a_finalizar->listaMetricas, destruir_metrica);
    }

    // Liberar el string nombre_archivo
    free(proceso_a_finalizar->nombre_archivo);

    // Finalmente, liberar el PCB
    free(proceso_a_finalizar);

    log_info(logger,"## %d - Finaliza el proceso",proceso_a_finalizar->pid);
}    


void uint32_to_str(uint32_t num, char* buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "%u", num);
}

void enviar_destruccion_proceso(uint32_t pid ,int conexion_memoria){

    t_paquete *paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = (uint32_t)DESTRUCCION_PROCESO;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t);

	paquete->codigo_operacion = (uint32_t)DESTRUCCION_PROCESO;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = sizeof(uint32_t);

	paquete->buffer->stream = malloc(paquete->buffer->size);

//	op_code | size buffer | pid |

    int offset = 0;
    memcpy(paquete->buffer->stream , &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);
	
	enviar_paquete(paquete, conexion_memoria);
	eliminar_paquete(paquete);
    
}


//    si kernel recibe que una syscall io o sjf con desalojo o dumpmemoria 
//debe mandarle la interrupcion por la conexion  interrup ?