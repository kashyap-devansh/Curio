#ifndef CONTROL_FLOW_H
#define CONTROL_FLOW_H

#include <stdio.h>
#include "symbol_table.h"
#include "tokenizer.h"
#include "context.h"




void jump_to_line(Context *ctx, int line_index);       // the line at line_index runs next (tokens->jump of if, else, while and repeat)






void handle_expression_if(const TokenList *tokens, Context *ctx, SymbolTable *table);       // if / while / repeat with any longer expression (parser.c)
void handle_expression_while(const TokenList *tokens, Context *ctx, SymbolTable *table);
void handle_expression_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table);

int floor_repeat_count(double count);      // rounds a repeat count down: 2.9 -> 2



int evalute_comparison_srting(const char *left_text, const char *right_text, TokenType operator_type, int *line_number);



#endif