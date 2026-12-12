#include <string.h>
#include "symbol_table.h"

Variable *find_variable(SymbolTable *table, const char *name) {
    for(int i = 0; i < table->count; i++) {
        if(strcmp(table->vars[i].name, name) == 0) {
            return &table->vars[i];
        }
    }

    return NULL;
}

Variable *add_variable(SymbolTable *table, const char *name, TokenType type) {
    if(table->count >= MAX_VARIABLES) return NULL;

    Variable *var = &table->vars[table->count++];
    strcpy(var->name, name);
    var->type = type;
    memset(&var->value, 0, sizeof(var->value));

    return var;
}

int variable_exists(const char *name, SymbolTable *table) {
    return find_variable(table, name) != NULL;
}