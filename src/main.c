#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interpreter.h"
#include "symbol_table.h"
#include "tokenizer.h"
#include "control_flow.h"
#include "error.h"

int main(int argc, char *argv[]) {
    if(argc < 2) {
        error_ez(E_FILE_NO_INPUT, 0, argv[0], "\0", '\0');
        return 1;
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

    Context ctx;

    ctx.file = file;
    ctx.line_number = 1;

    SymbolTable table;

    table.whole_count = 0;
    table.symbol_count = 0;
    table.real_count = 0;
    table.string_count = 0;
    table.bool_count = 0;

    char line[500];

    //----------------------------------------------------- Interpreter Loop --------------------------------------------------------    
    while(fgets(line, sizeof(line), ctx.file)) {
        line[strcspn(line, "\n")] = '\0';

        if(line[0] == '#') {
            ctx.line_number++;
            continue;
        }

        if(strlen(line) == 0) {
            ctx.line_number++;
            continue;
        }

        TokenList tokens = tokenize_line(line);

        interpret(tokens, line, &ctx, &table);

        ctx.line_number++;
    }
    
    fclose(file);

    return 0;
}