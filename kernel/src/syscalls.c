#include "syscalls.h"

void init_proc(char*archivo, uint32_t tamanio_archivo){
    uint32_t pid_nuevo = obtener_pid();
    
    push_cola_new(crear_pcb(pid_nuevo,archivo,tamanio_archivo));
    sem_post(&sem_nuevo_proceso);
    //avisamos a CPU que terminamos asi ejecuta la sig instruccion en donde llamemos init_proc 
    //ya sea en atender cliente cpu o algo asi ya que aca no tenemos la conexion
}
void exit(){
    
    //cuando cpu lee la syscalls EXIT lo manda aca o cuando hay desconexion io o memoria da error en DUMP

    //hago el log de metricas de estado 
    //libero pcb del proceso recibido
    //trato de que uno o mas  procesos puedan pasar de SUSP/READY A READY
    //si SUSP/READY esta vacio paso uno o mas  de NEW a READY

}

    
    
    //si kernel recibe que una syscall io o sjf con desalojo o dumpmemoria 
    //debe mandarle la interrupcion por la conexion  interrup ?