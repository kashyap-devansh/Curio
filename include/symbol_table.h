#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "tokenizer.h"
#define MAX_VARIABLES 500

//---------------------------------------------- DATA TYPES ---------------------------------

typedef struct Variable {
    char name[100];
    TokenType type;
    union {
        int whole; // for integers
        double real; // for float
        char symbol; // for char
        char string[400]; // for strings
        short boolean; // for bool
    } value;
} Variable;

//---------------------------------------------- SYMBOL TABLE ---------------------------------

typedef struct SymbolTable {
    Variable vars[MAX_VARIABLES];
    int count;
} SymbolTable;

Variable *find_variable(SymbolTable *table, const char *name);
Variable *add_variable(SymbolTable *table, const char *name, TokenType type);
int variable_exists(const char *name, SymbolTable *table);  // Function to check if the variable name already exists or not

#endif