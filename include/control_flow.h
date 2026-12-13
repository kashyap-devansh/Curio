#ifndef CONTROL_FLOW_H
#define CONTROL_FLOW_H

#include <stdio.h>
#include "symbol_table.h"
#include "tokenizer.h"
#include "context.h"

void handle_bool_if(const TokenList *tokens, Context *ctx, SymbolTable *table);

void handle_comparison_if(const TokenList *tokens, Context *ctx, SymbolTable *table);

void handle_logical_if(const TokenList *tokens, Context *ctx, SymbolTable *table);

int skip_until_else_or_endif(Context *ctx);

int skip_until_endif(Context *ctx);

int skip_until_endwhile(Context *ctx);

void handle_bool_while(const TokenList *tokens, Context *ctx, SymbolTable *table);

void handle_comparsion_while(const TokenList *tokens, Context *ctx, SymbolTable *table);

void handle_logical_while(const TokenList *tokens, Context *ctx, SymbolTable *table);

void handle_simple_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table);

void handle_arthmetic_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table);

void handle_expression_if(const TokenList *tokens, Context *ctx, SymbolTable *table);       // if / while / repeat with any longer expression (parser.c)
void handle_expression_while(const TokenList *tokens, Context *ctx, SymbolTable *table);
void handle_expression_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table);

int skip_until_endrepeat(Context *ctx);

int control_loop(Context *ctx, TokenType loop_type);

int floor_repeat_count(double count);      // rounds a repeat count down: 2.9 -> 2
int get_repeat_value(const Token *count_token, SymbolTable *table, int line_number);

int resolve_bool_value(const Token *token, SymbolTable *table, int *line_number);

int evaluate_comparison_numeric(double left, double right, TokenType operator_type, int *line_number);

int evalute_comparison_srting(const char *left_text, const char *right_text, TokenType operator_type, int *line_number);

int evalute_logical_op(int left, int right, const Token *operator_token, int *line_number);

void resolve_value(const Token *token, double *out_num, int *found_num, const char **out_str, int *is_string, SymbolTable *table,int line_number);

#endif