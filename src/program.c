#include <stdlib.h>
#include <string.h>

#include "program.h"
#include "parser.h"
#include "assignment.h"
#include "error.h"
#include "tokenizer.h"

#define FIRST_CAPACITY 64

// Reads the whole .cuo file once and tokenizes every line, so loops never have to read or tokenize a line again
void load_program(FILE *source_file, Program *program) {
    char line_text[MAX_LINE_LENGTH];
    int capacity = 0;

    program->lines = NULL;
    program->line_count = 0;

    while(fgets(line_text, sizeof(line_text), source_file)) {
        int line_number = program->line_count + 1;

        if(strchr(line_text, '\n') == NULL) {      // no '\n': either the line did not fit in line_text, or it is the last line of the file
            int next_char = fgetc(source_file);

            if(next_char != EOF && next_char != '\n') {
                error_ez(E_FILE_LINE_TOO_LONG, line_number, NULL, NULL, '\0');
                exit(1);
            }
        }

        if(program->line_count == capacity) {      // array is full: make it twice as big
            int bigger_capacity = (capacity == 0) ? FIRST_CAPACITY : capacity * 2;
            ProgramLine *bigger_lines = realloc(program->lines, bigger_capacity * sizeof(ProgramLine));

            if(bigger_lines == NULL) {
                error_ez(E_RUNTIME_OUT_OF_MEMORY, line_number, NULL, NULL, '\0');
                exit(1);
            }

            program->lines = bigger_lines;
            capacity = bigger_capacity;
        }

        line_text[strcspn(line_text, "\n")] = '\0';

        ProgramLine *new_line = &program->lines[program->line_count++];

        new_line->is_comment_or_blank = (line_text[0] == '#' || line_text[0] == '\0');
        new_line->tokens = tokenize_line(line_text, line_number);
        new_line->tokens.set_kind = SET_NOT_CHECKED;

        if(new_line->tokens.token[0].type == TOK_SET) {     // find the kind of 'set' now, so set_ez doesn't work it out every time the line runs
            new_line->tokens.set_kind = find_set_kind(&new_line->tokens);
        }
    }

    // Build the expression trees only now, after the last line is read: the tree keeps pointers to the tokens of its line,
    // and realloc above can move every line to a new place in memory while the file is still being read
    for(int i = 0; i < program->line_count; i++) {
        TokenList *tokens = &program->lines[i].tokens;

        int needs_tree = 0;
        int start = 0;
        TokenType end_type = TOK_END;

        if(tokens->set_kind == SET_EXPRESSION) {
            needs_tree = 1;
            start = 3;
            end_type = TOK_END;
        }
        else if(tokens->token[0].type == TOK_IF && tokens->count > 3 && tokens->count != 4 && tokens->count != 6 && tokens->count != 10) {
            needs_tree = 1;
            start = 1;
            end_type = TOK_THEN;
        }
        else if(tokens->token[0].type == TOK_WHILE_LOOP && tokens->count > 3 && tokens->count != 4 && tokens->count != 6 && tokens->count != 10) {
            needs_tree = 1;
            start = 1;
            end_type = TOK_DO;
        }
        else if(tokens->token[0].type == TOK_REPEAT_LOOP && tokens->count > 3 && tokens->count != 4) {      // every repeat with math (repeat a + 1 times) uses the tree, so real counts are rounded down the same way
            needs_tree = 1;
            start = 1;
            end_type = TOK_TIMES;
        }

        if(needs_tree) {
            Expression *expression = malloc(sizeof(Expression));

            if(expression == NULL) {
                error_ez(E_RUNTIME_OUT_OF_MEMORY, i + 1, NULL, NULL, '\0');
                exit(1);
            }

            parse_expression(tokens, expression, start, end_type, i + 1);
            tokens->expression = expression;
        }
    }
}

void free_program(Program *program) {
    for(int i = 0; i < program->line_count; i++) {
        free(program->lines[i].tokens.expression);
    }

    free(program->lines);

    program->lines = NULL;
    program->line_count = 0;
}
