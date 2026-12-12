#ifndef ASSIGNMENT_H
#define ASSIGNMENT_H

#include "tokenizer.h"
#include "symbol_table.h"
#include "error.h"

typedef enum {
    ASSIGN_OK,
    ASSIGN_NOT,
    EQUAL_NOT
} assign_check_list;

assign_check_list is_literal_assignment(const TokenList *tokens);

assign_check_list is_variable_copy(const TokenList *tokens);

assign_check_list is_literal_arithmetic_exp(const TokenList *tokens);

assign_check_list is_arithmetic_exp_copy(const TokenList *tokens);

assign_check_list is_mixed_arthmetic_exp(const TokenList *tokens);

assign_check_list is_variable_comparison_exp(const TokenList *tokens);

assign_check_list is_logical_exp(const TokenList *tokens);

assign_check_list is_not_exp(const TokenList *tokens);

assign_check_list is_negate_exp(const TokenList *tokens);

void assign_literal(Token variable_token, Token value_token, SymbolTable *table, int line_number);

void assign_copy(Token variable_token, Token value_token, SymbolTable *table, int line_number);

void assign_literal_arithemitic_exp(Token variable_token, Token left, Token operator_token, Token right, SymbolTable *table, int line_number);

void assign_variable_arithemitic_exp(Token variable_token, Token left, Token operator_token, Token right, SymbolTable *table, int line_number);

void assign_variable_comparison(Token variable_token, Token left, Token operator_token, Token right, SymbolTable *table, int line_number);

void assign_logical_exp(Token variable_token, Token left, Token operator_token, Token right, SymbolTable *table, int line_number);

void assign_not(Token variable_token, Token operand, SymbolTable *table, int line_number);

void assign_negate(Token variable_token, Token operand, SymbolTable *table, int line_number);

void assign_numeric_result(Token variable_token, double result, SymbolTable *table, int line_number);

int is_bool_variable(char *name, SymbolTable *table);

void get_variable_value(Token *left, Token *right, double *out_left_number, double *out_right_number, char **out_left_text, char **out_right_text, SymbolTable *table, int line_number);

#endif