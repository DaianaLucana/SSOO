#include <liberarRecursosMemoria.h>

void destruir_diccionario_instrucciones() {
    // "Tomá liberar_instrucciones y tratala como si fuera una función que recibe (char*, void*)"
	dictionary_iterator(dicc_pids_con_instrucciones, (void(*)(char*, void*))liberar_instrucciones);
	dictionary_destroy(dicc_pids_con_instrucciones); // libera las claves también
}

//La funcion que recibe dictionary_iterator esta hecha para trabajar una key y un value, por eso son void* y char*, pero lo casteo a lista
void liberar_instrucciones(char* key, t_list* instrucciones) {
	// Itero la lista y libero cada instrucción
	list_destroy_and_destroy_elements(instrucciones, free);
	
	//free(key); // porque se hizo strdup de key_pid --> ahora no
}