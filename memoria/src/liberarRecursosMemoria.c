#include <liberarRecursosMemoria.h>

void destruir_diccionario_instrucciones() {
    // "Tomá liberar_instrucciones y tratala como si fuera una función que recibe (char*, void*)"
	dictionary_iterator(dicc_pids_con_instrucciones, (void(*)(char*, void*))liberar_instrucciones);
	dictionary_destroy(dicc_pids_con_instrucciones); // libera las claves también
}

void liberar_instrucciones(char* key, t_list* instrucciones) {
	for (int i = 0; i < list_size(instrucciones); i++) {
		free(list_get(instrucciones, i)); // liberar cada string (strdup)
	}
	list_destroy(instrucciones); // libera la lista
	free(key); // porque hiciste strdup de key_pid
}