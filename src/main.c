#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interpreter.h"
#include "symbol_table.h"
#include "tokenizer.h"
#include "control_flow.h"
#include "program.h"
#include "error.h"
#include "version.h"

int main(int argc, char *argv[]) {
    if(argc < 2) {
        error_ez(E_FILE_NO_INPUT, 0, argv[0], "\0", '\0');
        return 1;
    }

    if(strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0) {      // curio --version
        printf("Curio %s (released %s)\n", CURIO_VERSION, CURIO_RELEASE_DATE);
        return 0;
    }

    size_t len = strlen(argv[1]);

    if (len < 4 || strcmp(argv[1] + len - 4, ".cuo") != 0) {
        error_ez(E_FILE_WRONG_EXTENSION, 0, NULL, NULL, '\0');
        exit(EXIT_FAILURE);
    }
    
    FILE *file = fopen(argv[1], "r"); 

    if(file == NULL) {
        error_ez(E_FILE_CANNOT_OPEN,0, argv[1], "\0", '\0');
        return 1;
    }

    Program program;
    load_program(file, &program);    // read and tokenize the whole file once

    fclose(file);

    Context ctx;

    ctx.program = &program;
    ctx.next_line = 0;
    ctx.line_number = 1;

    static SymbolTable table;
    init_table(&table);

    //----------------------------------------------------- Interpreter Loop --------------------------------------------------------    
    while(ctx.next_line < program.line_count) {
        const ProgramLine *current_line = &program.lines[ctx.next_line++];

        if(current_line->is_comment_or_blank) {
            ctx.line_number++;
            continue;
        }

        interpret(&current_line->tokens, &ctx, &table);

        ctx.line_number++;
    }
    
    free_program(&program);

    return 0;
}