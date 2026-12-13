#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "symbol_table.h"
#include "tokenizer.h"
#include "assignment.h"
#include "control_flow.h"
#include "context.h"

// Function to dispatch execution based on the first token
void interpret(const TokenList *tokens, Context *ctx, SymbolTable *table);

// Function to Make [declare] the variable
void make_ez(const TokenList *tokens, int line_number, SymbolTable *table);

// Function to SET [assign] the value for variable
void set_ez(const TokenList *tokens, int line_number, SymbolTable *table);

// Function to print [ printf -----> print ]
void print_ez(const TokenList *tokens, int line_number, SymbolTable *table);

int is_plain_name(const char *text);     // 1 if the text inside { } is only a variable name

void print_expression(const char *expression_text, SymbolTable *table, int line_number);     // print "{a + 1}": calculates and prints any expression

// Function to take input from user [ scanf -----> take]
void take_ez(const TokenList *tokens, int line_number, SymbolTable *table); 

// Function to Dispatch different If statements
void if_ez(const TokenList *tokens, Context *ctx, SymbolTable *table);

// Function to Dispatch different While statements
void while_ez(const TokenList *tokens, Context *ctx, SymbolTable *table);

// Function to Dispatch different Repeat statements
void repeat_ez(const TokenList *tokens, Context *ctx, SymbolTable *table);

// Function to get the value of variable for SET [assign]
double get_value(Variable *variable, const char *name, int line_number);

char get_char_value(Variable *variable, const Token *name_token, int line_number);

char *get_string_value(Variable *variable, const Token *name_token, int line_number);

#endif