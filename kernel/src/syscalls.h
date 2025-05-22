#ifndef SYSCALLS_H
#define SYSCALLS_H
#include "interfaz.h" // la necesito si quiero usar el pid global

void syscall_init_proc(char*archivo, uint32_t tamanio_archivo);
void syscall_exit(pcb* pcb_a_finalizar);
void mostrar_metricas_finales(pcb* pcb_finalizado);
void destruir_metrica(void* metrica);
void liberar_pcb(pcb* proceso_a_finalizar);



#endif