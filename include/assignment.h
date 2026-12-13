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





















void assign_string_expression(Variable *target, const Expression *expression, SymbolTable *table, int line_number);    // writes the text result into a string variable
void assign_expression(const Token *variable_token, const Expression *expression, SymbolTable *table, int line_number);



#endif
