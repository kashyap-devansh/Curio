#ifndef ASSIGNMENT_H
#define ASSIGNMENT_H

#include "tokenizer.h"
#include "symbol_table.h"
#include "parser.h"
#include "error.h"

typedef enum {
    ASSIGN_OK,
    ASSIGN_NOT,
    EQUAL_NOT
} assign_check_list;

typedef enum {
    SET_NOT_CHECKED,            // the line is not a 'set' line
    SET_COPY,                   // set x = y
    SET_LITERAL,                // set x = 5
    SET_NOT,                    // set x = ! y
    SET_NEGATE,                 // set x = -y
    SET_VARIABLE_ARITHMETIC,    // set x = a + b   or   set x = a + 1
    SET_LITERAL_ARITHMETIC,     // set x = 1 + 2
    SET_COMPARISON,             // set b = a < 5
    SET_LOGICAL,                // set b = a && c
    SET_EXPRESSION,             // set x = (a + b) * c
    SET_COMPLEX                 // none of the above
} set_kind_list;

set_kind_list find_set_kind(const TokenList *tokens);    // Finds which kind of 'set' a line is, once, when the program is loaded

assign_check_list is_literal_assignment(const TokenList *tokens);

assign_check_list is_variable_copy(const TokenList *tokens);

assign_check_list is_literal_arithmetic_exp(const TokenList *tokens);

assign_check_list is_arithmetic_exp_copy(const TokenList *tokens);

assign_check_list is_mixed_arthmetic_exp(const TokenList *tokens);

assign_check_list is_variable_comparison_exp(const TokenList *tokens);

assign_check_list is_logical_exp(const TokenList *tokens);

assign_check_list is_not_exp(const TokenList *tokens);

assign_check_list is_negate_exp(const TokenList *tokens);

void assign_literal(const Token *variable_token, const Token *value_token, SymbolTable *table, int line_number);

void assign_copy(const Token *variable_token, const Token *value_token, SymbolTable *table, int line_number);

void assign_literal_arithemitic_exp(const Token *variable_token, const Token *left, const Token *operator_token, const Token *right, SymbolTable *table, int line_number);

void assign_variable_arithemitic_exp(const Token *variable_token, const Token *left, const Token *operator_token, const Token *right, SymbolTable *table, int line_number);

void assign_variable_comparison(const Token *variable_token, const Token *left, const Token *operator_token, const Token *right, SymbolTable *table, int line_number);

void assign_logical_exp(const Token *variable_token, const Token *left, const Token *operator_token, const Token *right, SymbolTable *table, int line_number);

void assign_not(const Token *variable_token, const Token *operand, SymbolTable *table, int line_number);

void assign_negate(const Token *variable_token, const Token *operand, SymbolTable *table, int line_number);

void assign_numeric_result(Token variable_token, double result, SymbolTable *table, int line_number);

void assign_expression(const Token *variable_token, const Expression *expression, SymbolTable *table, int line_number);

int is_bool_variable(char *name, SymbolTable *table);

void get_variable_value(const Token *left, const Token *right, double *out_left_number, double *out_right_number, const char **out_left_text, const char **out_right_text, SymbolTable *table, int line_number);

#endif
