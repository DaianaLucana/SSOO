#include "syscalls.h"
//tambien deberia recibir el pid? ya que en modulo kernel-ejecucion dice que kernel 
//se queda a la espera de que cpu le devuelva el pid junto el motivo por el que fue devuelto
//y asi con eso hago el log con el pid que dice que syscall utilizo el pid
//init_proc puede recibir mas argumentos?
void init_proc(char*archivo, uint32_t tamanio_archivo){
    uint32_t pid_nuevo = obtener_pid();
    //incremento el pid
    //deberia incrementar su contador de veces en ESTADO NEW ? ya que es solo una vez
    //o es mejor que lo haga push_cola_new?
    // void incrementar_veces_en(pcb_t* pcb,int estado){
    // metrica_estado_tiempo* elem = list_get(pcb->listaMetricas,estado);
    //  elem->cantidadDeVecesQueEstuvo +=1;
    //  }
    //void push_cola_new(pcb* pcb_proceso) {
    //  incrementar_veces_en(pcb_proceso,0);
    // pthread_mutex_lock(&MUTEX_COLA_NEW); 
    // queue_push(colaNew, pcb_proceso);
    // pthread_mutex_unlock(&MUTEX_COLA_NEW);
    // }
    // 
    push_cola_new(crear_pcb(pid_nuevo,archivo,tamanio_archivo));
    sem_post(&sem_nuevo_proceso);
    //avisamos a CPU que terminamos asi ejecuta la sig instruccion en donde llamemos init_proc 
    //ya sea en atender cliente cpu o algo asi ya que aca no tenemos la conexion
}
void exit(){

}