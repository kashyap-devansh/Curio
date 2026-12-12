#ifndef CONTEXT_H
#define CONTEXT_H

#include <stdio.h>

//---------------------------------------------- RUN CONTEXT ---------------------------------

typedef struct Context {
    FILE *file;         // the .cuo file being executed
    int line_number;    // line currently being executed
} Context;  // where the interpreter currently is in the program

#endif