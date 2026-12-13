#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "tokenizer.h"
#define MAX_VARIABLES 500
#define MAX_STRING_SIZE 400     // a string variable holds at most 399 characters + the ending '\0'
#define TABLE_SIZE 1024

//---------------------------------------------- DATA TYPES ---------------------------------

typedef struct Variable {
    int used;
    unsigned int hash;
    char name[100];
    TokenType type;
    union {
        int whole; // for integers
        double real; // for float
        char symbol; // for char
        char string[MAX_STRING_SIZE]; // for strings
        short boolean; // for bool
    } value;
} Variable;

//---------------------------------------------- SYMBOL TABLE ---------------------------------

typedef struct SymbolTable {
    Variable vars[TABLE_SIZE];
    int count;
} SymbolTable;

void init_table(SymbolTable *table);
Variable *find_variable(SymbolTable *table, const char *name);
Variable *find_token_variable(SymbolTable *table, const Token *token);    // Same as find_variable, but the token remembers the answer
Variable *add_variable(SymbolTable *table, const char *name, TokenType type);
int variable_exists(const char *name, SymbolTable *table);  // Function to check if the variable name already exists or not

#endif