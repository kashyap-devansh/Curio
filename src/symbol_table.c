#include <string.h>
#include "symbol_table.h"

// CHeck if a variable name already exits in any type list
int variable_exists(char *name, SymbolTable *table) {
    for(int i = 0; i < table->whole_count; i++) {         // Check for already existed whole [int] variable name
        if(strcmp(table->num[i].name, name) == 0) {
            return 1;
        }
    }
    
    for(int i = 0; i < table->symbol_count; i++) {        // Check for already existed symbol [char] variable name
        if(strcmp(table->chara[i].name, name) == 0) {
            return 1;
        }
    }

    for(int i = 0; i < table->real_count; i++) {
        if(strcmp(table->decimal[i].name, name) == 0) {   // Check for already existed real [float] variable name
            return 1;
        }
    }

    for(int i = 0; i < table->string_count; i++) {        // Check for already existed string [char str[]] variable name   
        if(strcmp(table->str[i].name, name) == 0) {
            return 1;
        }
    }

    for(int i = 0; i < table->bool_count; i++) {        // Check for already existed bool [0|1] variable name
        if(strcmp(table->truth[i].name, name) == 0) {
            return 1;
        }
    }
 
    return 0;
}