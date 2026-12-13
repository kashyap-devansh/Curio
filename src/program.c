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
    }

    // Build the expression trees only now, after the last line is read: the tree keeps pointers to the tokens of its line,
    // and realloc above can move every line to a new place in memory while the file is still being read
    for(int i = 0; i < program->line_count; i++) {
        TokenList *tokens = &program->lines[i].tokens;

        int needs_tree = 0;
        int start = 0;
        TokenType end_type = TOK_END;

        // every set, if, while and repeat goes through the expression parser, short or long: set a = 5 and set a = (b + 1) * 2 the same way
        if(tokens->token[0].type == TOK_SET && tokens->count >= 5 && tokens->token[2].type == TOK_EQUAL) {     // set x = value (set_ez reports a missing = or value)
            needs_tree = 1;
            start = 3;
            end_type = TOK_END;
        }
        else if(tokens->token[0].type == TOK_IF && tokens->count > 3) {
            needs_tree = 1;
            start = 1;
            end_type = TOK_THEN;
        }
        else if(tokens->token[0].type == TOK_WHILE_LOOP && tokens->count > 3) {
            needs_tree = 1;
            start = 1;
            end_type = TOK_DO;
        }
        else if(tokens->token[0].type == TOK_REPEAT_LOOP && tokens->count > 3) {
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

    find_jumps(program);
}

// index of the line that ends the block opened at 'start': counts nested blocks of the same kind, so
// while ... while ... endwhile ... endwhile gives the outer endwhile. -1 if the block is never closed
int find_block_end(const Program *program, int start, TokenType open_type, TokenType close_type) {
    int depth = 1;

    for(int i = start + 1; i < program->line_count; i++) {
        const TokenList *tokens = &program->lines[i].tokens;

        if(tokens->count == 0) continue;

        if(tokens->token[0].type == open_type) depth++;

        if(tokens->token[0].type == close_type) {
            depth--;
            if(depth == 0) return i;
        }
    }

    return -1;
}

// where a false if goes: its own else (not the else of an if inside it), or its endif if it has no else. -1 if it has neither
int find_else_or_endif(const Program *program, int start) {
    int depth = 1;

    for(int i = start + 1; i < program->line_count; i++) {
        const TokenList *tokens = &program->lines[i].tokens;

        if(tokens->count == 0) continue;

        if(tokens->token[0].type == TOK_IF) depth++;

        if(tokens->token[0].type == TOK_END_IF) depth--;

        if(depth == 1 && tokens->token[0].type == TOK_ELSE) return i;

        if(depth == 0) return i;
    }

    return -1;
}

// finds where every block ends, once, so the loops and ifs jump straight there instead of searching line by line every time they run
void find_jumps(Program *program) {
    for(int i = 0; i < program->line_count; i++) {
        TokenList *tokens = &program->lines[i].tokens;

        if(tokens->count == 0) continue;

        switch(tokens->token[0].type) {
            case TOK_IF : tokens->jump = find_else_or_endif(program, i); break;
            case TOK_ELSE : tokens->jump = find_block_end(program, i, TOK_IF, TOK_END_IF); break;
            case TOK_WHILE_LOOP : tokens->jump = find_block_end(program, i, TOK_WHILE_LOOP, TOK_END_WHILE); break;
            case TOK_REPEAT_LOOP : tokens->jump = find_block_end(program, i, TOK_REPEAT_LOOP, TOK_END_REPEAT); break;
            default : break;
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
