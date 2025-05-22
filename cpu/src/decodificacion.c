#include "interfaz.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SIZE_CADENA 30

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


int comparar_instrucciones(const void* a, const void* b) {
    const char* clave = (const char*)a; //Clave
    const t_tabla_instruccion* instruccion = (const t_tabla_instruccion*)b; //Valor
    return strcmp(clave, instruccion->cadena);
}


void decode_execute(char* instruccion) { 
    t_instruccion operacion;
    int size_cadena = MAX_SIZE_CADENA;
    char* cadena = malloc(size_cadena);
    int i = 0;

    // Leer la cadena MIENTRAS sean digitos (isdigit)
    while(isalpha(instruccion[i]) || instruccion[i] == '_'){
        i++;
    }
    strncpy(cadena, instruccion, i - 1);
    i++; // Salto de espacio

    t_tabla_instruccion* instruccionEncontrada = bsearch(cadena, tabla, sizeof(tabla)/sizeof(t_tabla_instruccion), sizeof(t_tabla_instruccion), comparar_instrucciones);

    // Bsearch devuelve NULL si no encuentra la instruccion, pero como no habra errores lexicos ni sintacticos no se verifica
    t_instruccion operacion = instruccionEncontrada->operacion;

    switch(operacion) {
        case INST_NOOP:  // No hace nada
            free(cadena);
            break;

        case INST_WRITE: // WRITE <direccion[int]> <datos[string]>
            int direccion = 0;
            char* datos   = malloc(size_cadena);

            char* inicioCadena = instruccion + i; // se salta el espacio y se guarda la referencia del inicio de la cadena
            while(isdigit(instruccion[i])) {
                i++;
            }
            strncpy(cadena, inicioCadena, i - 1);
            direccion = atoi(cadena); // Se convierte la cadena a un entero

            inicioCadena = instruccion + i;
            while(isalpha(instruccion[i]) || instruccion[i] == '_') {
                i++;
            }
            strncpy(datos, inicioCadena, i);

            ejecutar(operacion, direccion, datos);    
            break;

        case INST_READ:
            // Ejecutar la instruccion READ
            break;
        case INST_GOTO:
            // Ejecutar la instruccion GOTO
            break;
        case INST_IO:
            // Ejecutar la instruccion IO
            break;
        case INST_INIT_PROC:
            // Ejecutar la instruccion INIT_PROC
            break;
        case INST_DUMP_MEMORY:
            // Ejecutar la instruccion DUMP_MEMORY
            break;
        case INST_EXIT:
            // Ejecutar la instruccion EXIT
            break;
    }

    // convertir la cadena a un entero
    // luego solicitar los parametros que necesite la operacion -> ejecutar la operacion

    // si todo se ejecuto correctamente, termina la funcion
}
