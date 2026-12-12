#include <string.h>
#include "symbol_table.h"

static unsigned int hash_name(const char *name) {
    unsigned int hash = 5381;

    for(int i = 0; name[i] != '\0'; i++) {
        hash = hash * 33 + (unsigned char)name[i];
    }

    return hash;
}

void init_table(SymbolTable *table) {
    for(int i = 0; i < TABLE_SIZE; i++) {
        table->vars[i].used = 0;
    }

    table->count = 0;
}

Variable *find_variable(SymbolTable *table, const char *name) {
    unsigned int hash = hash_name(name);
    unsigned int index = hash & (TABLE_SIZE - 1);

    while(table->vars[index].used) {
        Variable *var = &table->vars[index];

        if(var->hash == hash && strcmp(var->name, name) == 0) {
            return var;
        }

        index = (index + 1) & (TABLE_SIZE - 1);
    }

    return NULL;
}

// Finds the variable a name token refers to. The first time, it searches the table and the token remembers
// the answer, so every later run of the same line skips the search.
// This is safe because a variable never moves to another slot and is never deleted.
Variable *find_token_variable(SymbolTable *table, const Token *token) {
    if(token->variable == NULL) {
        Token *changeable_token = (Token *)token;   // tokens are read-only everywhere else; only this remembered pointer is written
        changeable_token->variable = find_variable(table, token->text);
    }

    return token->variable;
}

Variable *add_variable(SymbolTable *table, const char *name, TokenType type) {
    if(table->count >= MAX_VARIABLES) return NULL;

    unsigned int hash = hash_name(name);
    unsigned int index = hash & (TABLE_SIZE - 1);

    while(table->vars[index].used) {
        index = (index + 1) & (TABLE_SIZE - 1);
    }

    Variable *var = &table->vars[index];
    var->used = 1;
    var->hash = hash;
    strcpy(var->name, name);
    var->type = type;
    memset(&var->value, 0, sizeof(var->value));

    table->count++;
    return var;
}

int variable_exists(const char *name, SymbolTable *table) {
    return find_variable(table, name) != NULL;
}