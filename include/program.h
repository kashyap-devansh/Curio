#ifndef PROGRAM_H
#define PROGRAM_H

#include <stdio.h>
#include "tokenizer.h"

#define MAX_LINE_LENGTH 500    // fgets buffer: a line can have at most 499 characters (+ the ending '\0')

//---------------------------------------------- PROGRAM ---------------------------------

typedef struct ProgramLine {
    TokenList tokens;           // the line, already tokenized
    int is_comment_or_blank;    // 1 if the line starts with '#' or is empty
} ProgramLine;  // one line of the .cuo file

typedef struct Program {
    ProgramLine *lines;         // every line of the .cuo file, in order
    int line_count;             // how many lines the file has
} Program;  // the whole .cuo file, read and tokenized once before it runs

void load_program(FILE *source_file, Program *program);    // Reads and tokenizes every line of the file

void free_program(Program *program);                       // Frees the memory taken by load_program

int find_block_end(const Program *program, int start, TokenType open_type, TokenType close_type);   // index of the close_type line that ends the block opened at 'start' (nested blocks counted), -1 if none

int find_else_or_endif(const Program *program, int start);      // index of the else or endif of the if at 'start', -1 if none

void find_jumps(Program *program);      // fills tokens.jump of every if, else, while and repeat line

#endif
