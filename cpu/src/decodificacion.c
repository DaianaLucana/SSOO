#include "interfaz.h"
#include "ejecucion.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SIZE_CADENA 30

// Estas estructuras contienen la tabla de instrucciones para usarse con bsearch
typedef struct {
    char* cadena;
    t_instruccion operacion;
} t_tabla_instruccion;


const t_tabla_instruccion tabla[] = {
    {"DUMP_MEMORY", INST_DUMP_MEMORY},
    {"EXIT", INST_EXIT},
    {"GOTO", INST_GOTO},
    {"INIT_PROC", INST_INIT_PROC},
    {"IO", INST_IO},
    {"NOOP", INST_NOOP},
    {"READ", INST_READ},
    {"WRITE", INST_WRITE}
};

// Esta funcion compara la cadena con el contenido de la tabla
int comparar_instrucciones(const void* a, const void* b) {
    const char* clave = (const char*)a; //Clave
    const t_tabla_instruccion* instruccion = (const t_tabla_instruccion*)b; //Valor
    return strcmp(clave, instruccion->cadena);
}

// Dado una cadena de chars, el ptr de la cadena y un index devuelve una cadena hasta un espacio
char* obtener_cadena(char* instruccion, char* ptr, int* index) {
    char* cadena = malloc(MAX_SIZE_CADENA);
    int indexInicial = *index;

    while (isdigit(instruccion[*index]) || isalpha(instruccion[*index]) || instruccion[*index] == '_') {
        (*index)++;
    }

    strncpy(cadena, ptr, *index - indexInicial);
    cadena[*index] = '\0';

    return cadena;
}

// Dado una cadena de chars, el ptr de la cadena y un index devuelve un entero
int obtener_entero(char* instruccion, char* ptr, int* index) {
    char* cadena = malloc(MAX_SIZE_CADENA);
    int indexInicial = *index;

    while(isdigit(instruccion[*index])) {
        (*index)++;
    }

    strncpy(cadena, ptr, *index - indexInicial); // strncpy copia en cadena desde ptr hasta tam_cadena
    cadena[*index] = '\0'; 

    return atoi(cadena); // Se convierte la cadena a un entero
}


// Funcion principal para decode, que deriva en execute segun la instruccion recibida
<<<<<<< HEAD
t_instruccion decode_execute(char* instruccion, int conexion_kernel, uint32_t pid, uint32_t pc) { 
=======
t_instruccion decode_execute(char* instruccion, int conexion_kernel, int conexion_memoria, uint32_t pid) { 
>>>>>>> axel

    //Lee la cadena MIENTRAS sean digitos y la guarda en cadena
    int i = 0;
    char* ptr = instruccion;
    char* cadena = obtener_cadena(instruccion, ptr, &i);
    i++;

    log_info(logger, "Instruccion: %s", cadena);
    t_tabla_instruccion* instruccionEncontrada = bsearch(cadena, tabla, sizeof(tabla)/sizeof(t_tabla_instruccion), sizeof(t_tabla_instruccion), comparar_instrucciones);

    //Bsearch devuelve NULL si no encuentra la instruccion, pero como no habra errores lexicos ni sintacticos no se verifica
    t_instruccion operacion = instruccionEncontrada->operacion;

    // Dada la operacion obtenida
    // se solicitan los argumentos segun se requiera
    switch(operacion) {
        case INST_NOOP:  // No hace nada
            log_info(logger, "## PID: %d - Ejecutando INST_NOOP sin parametros", pid);
            free(cadena);
            break;

        case INST_WRITE: { // WRITE <direccion[int]> <datos[string]>
            uint32_t direccion = 0;
            char* datos;

            ptr = instruccion + i; // se salta el espacio y se guarda la referencia del ptr de la cadena
            direccion = obtener_entero(instruccion, ptr, &i);
            i++; // se salta el espacio

            ptr = instruccion + i;
            datos = obtener_cadena(instruccion, ptr, &i);
            
<<<<<<< HEAD
            ejecutar_write(direccion, datos,pid);   
=======
            log_info(logger, "## PID: %d - Ejecutando INST_WRITE con parametros: direccion=%d, datos=%s", pid, direccion, datos);
            ejecutar_write(pid, direccion, datos, conexion_memoria);   
>>>>>>> axel
            break;
        }
            
        case INST_READ: { // READ <direccion[int]> <tamanio[int]>
            uint32_t direccion = 0;
            uint32_t tamanio   = 0;    

            ptr = instruccion + i;
            direccion = obtener_entero(instruccion, ptr, &i);
            i++; // se salta el espacio

            ptr = instruccion + i;
            tamanio = obtener_entero(instruccion, ptr, &i);

            log_info(logger, "## PID: %d - Ejecutando INST_READ con parametros: direccion=%d, tamanio=%d", pid, direccion, tamanio);
            ejecutar_read(pid, direccion, tamanio, conexion_memoria);
            break;
        }
            
        case INST_GOTO: { // GOTO <valor[int]>
            uint32_t valor = 0;

            ptr = instruccion + i;
            valor = obtener_entero(instruccion, ptr, &i);

<<<<<<< HEAD
            ejecutar_goto(valor,&pc,pid);
=======
            log_info(logger, "## PID: %d - Ejecutando INST_GOTO con parametro: valor=%d", pid, valor);
            ejecutar_goto(valor);
>>>>>>> axel
            break;
        }

        case INST_IO: { // IO <dispositivo[string]> <tiempo[int]>
            char* dispositivo;
            uint32_t tiempo = 0;

            ptr = instruccion + i;
            dispositivo = obtener_cadena(instruccion, ptr, &i);
            i++; // se salta el espacio

            ptr = instruccion + i;
            tiempo = obtener_entero(instruccion, ptr, &i);

<<<<<<< HEAD
            ejecutar_io(dispositivo, tiempo,pid,conexion_kernel);
=======
            log_info(logger, "## PID: %d - Ejecutando INST_IO con parametros: dispositivo=%s, tiempo=%d", pid, dispositivo, tiempo);
            ejecutar_io(dispositivo, tiempo);
>>>>>>> axel
            break;
        }
            
        case INST_INIT_PROC: { // INIT_PROC <archivo[string]> <tamanio[int]>
            char* archivo;
            uint32_t tamanio = 0;
            
            ptr = instruccion + i;
            archivo = obtener_cadena(instruccion, ptr, &i);
            i++; // se salta el espacio
            
            ptr = instruccion + i;
            tamanio = obtener_entero(instruccion, ptr, &i);

<<<<<<< HEAD
            ejecutar_init_proc(archivo,tamanio,conexion_kernel,pid);
=======
            log_info(logger, "## PID: %d - Ejecutando INST_INIT_PROC con parametros: archivo=%s, tamanio=%d", pid, archivo, tamanio);
            ejecutar_init_proc(archivo, tamanio,conexion_kernel);
>>>>>>> axel
            break;
        }

        case INST_DUMP_MEMORY: // NO TIENE ARGUMENTOS
            log_info(logger, "## PID: %d - Ejecutando INST_DUMP_MEMORY sin parametros", pid);
            ejecutar_dump_memory();
            break;

<<<<<<< HEAD
        case INST_EXIT: // FINALIZA EL PROCESO 
            ejecutar_exit(conexion_kernel,pid);
=======
        case INST_EXIT: // FINALIZA EL PROCESO
            log_info(logger, "## PID: %d - Ejecutando INST_EXIT", pid); 
            ejecutar_exit();
>>>>>>> axel
            break;

        default:
            // Si no se reconoce la operacion, se logea el error y sale de la funcion
            log_error(logger, "Instruccion no reconocida: %s", cadena);
            free(cadena);
            return;
    }

    // si todo se ejecuto correctamente, termina la funcion y prosigue a la siguiente etapa
    return operacion; // se retorna la operacion para verificar si debe terminarse el ciclo
}
