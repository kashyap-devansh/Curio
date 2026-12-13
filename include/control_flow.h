#ifndef CONTROL_FLOW_H
#define CONTROL_FLOW_H

#include <stdio.h>
#include "symbol_table.h"
#include "tokenizer.h"
#include "context.h"




int skip_until_else_or_endif(Context *ctx);

int skip_until_endif(Context *ctx);

int skip_until_endwhile(Context *ctx);






void handle_expression_if(const TokenList *tokens, Context *ctx, SymbolTable *table);       // if / while / repeat with any longer expression (parser.c)
void handle_expression_while(const TokenList *tokens, Context *ctx, SymbolTable *table);
void handle_expression_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table);

int skip_until_endrepeat(Context *ctx);

int control_loop(Context *ctx, TokenType loop_type);

int floor_repeat_count(double count);      // rounds a repeat count down: 2.9 -> 2



int evalute_comparison_srting(const char *left_text, const char *right_text, TokenType operator_type, int *line_number);



#endif