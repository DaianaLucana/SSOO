#include "ejecucion.h"
#include <stbool.h>

bool execute(char* operacion) {

    bool resultado;
    // Obtenida la instruccion, se ejecuta la operacion asociada
    // Las operaciones estan previamente definidas y son:
    // NOOP, READ, WRITE, GOTO
    // IO, INIT_PROC, DUMP_MEMORY, EXIT
    // Las 4 ultimas son syscalls "camufladas" y deberan ser atendidas por el kernel

    return resultado;
}