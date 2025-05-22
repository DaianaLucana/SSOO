#include "syscalls.h"

void syscall_init_proc(char*archivo, uint32_t tamanio_archivo){
    uint32_t pid_nuevo = obtener_pid();
    
    push_cola_new(crear_pcb(pid_nuevo,archivo,tamanio_archivo));
    sem_post(&sem_nuevo_proceso);
    //avisamos a CPU que terminamos asi ejecuta la sig instruccion en donde llamemos init_proc 
    //ya sea en atender cliente cpu o algo asi ya que aca no tenemos la conexion
}
void syscall_exit(pcb* pcb_a_finalizar){
    
    //cuando cpu lee la syscalls EXIT lo manda aca o cuando hay desconexion io o memoria da error en DUMP
    //hago el log de metricas de estado o deberia hacerlo despues de liberarlo pero perderia el pcb?
    log_info(logger, "## (%d)- Finaliza el proceso",pcb_a_finalizar->pid);
    mostrar_metricas_finales(pcb_a_finalizar);
    //libero pcb del proceso recibido
    liberar_pcb(pcb_a_finalizar);
    if(	!queue_is_empty (colaSuspReady)){
        //trato de que uno o mas  procesos puedan pasar de SUSP/READY A READY
    }else{
        //si SUSP/READY esta vacio paso uno o mas  de NEW a READY
        planificador_largo_plazo();
    }
    
    

}
void mostrar_metricas_finales(pcb* pcb_finalizado){
    char* metricas = string_new ();
   
    for(int i = 0; i< CANT_ESTADOS; i++){
     metrica_estado_tiempo* aux_metricas = list_get(pcb_finalizado->listaMetricas, i);

     char* aux = string_from_format("%s %d %d ,",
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
}    
    //si kernel recibe que una syscall io o sjf con desalojo o dumpmemoria 
    //debe mandarle la interrupcion por la conexion  interrup ?