#ifndef CONTEXT_H
#define CONTEXT_H

#include "program.h"

//---------------------------------------------- RUN CONTEXT ---------------------------------

typedef struct Context {
    const Program *program;     // every line of the .cuo file, already tokenized
    int next_line;              // index in program->lines of the next line to run
    int line_number;            // line currently being executed
} Context;  // where the interpreter currently is in the program

#endif