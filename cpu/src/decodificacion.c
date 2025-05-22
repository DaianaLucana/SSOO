#include "interfaz.h"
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
    {"NOOP", INST_NOOP},
    {"WRITE", INST_WRITE},
    {"READ", INST_READ},
    {"GOTO", INST_GOTO},
    {"IO", INST_IO},
    {"INIT_PROC", INST_INIT_PROC},
    {"DUMP_MEMORY", INST_DUMP_MEMORY},
    {"EXIT", INST_EXIT}
};

// Esta funcion compara la cadena con el contenido de la tabla
int comparar_instrucciones(const void* a, const void* b) {
    const char* clave = (const char*)a; //Clave
    const t_tabla_instruccion* instruccion = (const t_tabla_instruccion*)b; //Valor
    return strcmp(clave, instruccion->cadena);
}

// Dado una cadena de chars, el inicio de la cadena y un index devuelve una cadena hasta un espacio
char* obtener_cadena(char* instruccion, char* inicio, int* index) {
    char* cadena = malloc(MAX_SIZE_CADENA);

    while(isalpha(instruccion[index]) || instruccion[index] == '_') {
        index++;
    }
    strncpy(cadena, inicio, index - 1);
    cadena[index] = '\0'; 

    return cadena;
}

// Dado una cadena de chars, el inicio de la cadena y un index devuelve un entero
int obtener_entero(char* instruccion, char* inicio, int* index) {
    char* cadena = malloc(MAX_SIZE_CADENA);

    while(isdigit(instruccion[index])) {
        index++;
    }
    strncpy(cadena, inicio, index - 1);

    return atoi(cadena); // Se convierte la cadena a un entero
}


// Funcion principal para decode, que deriva en execute segun la instruccion recibida
void decode_execute(char* instruccion) { 
    t_instruccion operacion;
    char* cadena;
    int i = 0;

    // Lee la cadena MIENTRAS sean digitos y la guarda en cadena
    char* inicio = instruccion;
    cadena = obtener_cadena(instruccion, inicio, &i);
    i++;

    t_tabla_instruccion* instruccionEncontrada = bsearch(cadena, tabla, sizeof(tabla)/sizeof(t_tabla_instruccion), sizeof(t_tabla_instruccion), comparar_instrucciones);

    // Bsearch devuelve NULL si no encuentra la instruccion, pero como no habra errores lexicos ni sintacticos no se verifica
    t_instruccion operacion = instruccionEncontrada->operacion;

    // Dada la operacion obtenida
    // se solicitan los argumentos segun se requiera
    switch(operacion) {
        case INST_NOOP:  // No hace nada
            free(cadena);
            break;

        case INST_WRITE: // WRITE <direccion[int]> <datos[string]>
            int direccion = 0;
            char* datos;

            inicio = instruccion + i; // se salta el espacio y se guarda la referencia del inicio de la cadena
            direccion = obtener_entero(instruccion, inicio, &i);
            i++; // se salta el espacio

            inicio = instruccion + i;
            datos = obtener_cadena(instruccion, inicio, &i);

            ejecutar_write(direccion, datos);   
            break;

        case INST_READ: // READ <direccion[int]> <tamanio[int]>
            int direccion = 0;
            int tamanio   = 0;    

            inicio = instruccion + i;
            direccion = obtener_entero(instruccion, inicio, &i);
            i++; // se salta el espacio

            inicio = instruccion + i;
            tamanio = obtener_entero(instruccion, inicio, &i);

            ejecutar_read(direccion, tamanio);
            break;

        case INST_GOTO: // GOTO <valor[int]>
            int valor = 0;

            inicio = instruccion + i;
            valor = obtener_entero(instruccion, inicio, &i);

            ejecutar_goto(valor);
            break;

        case INST_IO: // IO <dispositivo[string]> <tiempo[int]>
            char* dispositivo;
            int tiempo = 0;

            inicio = instruccion + i;
            dispositivo = obtener_cadena(instruccion, inicio, &i);
            i++; // se salta el espacio

            inicio = instruccion + i;
            tiempo = obtener_entero(instruccion, inicio, &i);

            ejecutar_io(dispositivo, tiempo);
            break;

        case INST_INIT_PROC: // INIT_PROC <archivo[string]> <tamanio[int]>
            char* archivo;
            int tamanio = 0;
            
            inicio = instruccion + i;
            archivo = obtener_cadena(instruccion, inicio, &i);
            i++; // se salta el espacio
            
            inicio = instruccion + i;
            tamanio = obtener_entero(instruccion, inicio, &i);

            ejecutar_init_proc(archivo, tamanio);
            break;

        case INST_DUMP_MEMORY: // NO TIENE ARGUMENTOS
            ejecutar_dump_memory();
            break;

        case INST_EXIT: // FINALIZA EL PROCESO           
            ejecutar_exit();
            break;

        default:
            // Si no se reconoce la operacion, se logea el error y sale de la funcion
            log_error(logger, "Instruccion no reconocida: %s", cadena);
            free(cadena);
            return;
    }

    // si todo se ejecuto correctamente, termina la funcion y prosigue a la siguiente etapa
}
