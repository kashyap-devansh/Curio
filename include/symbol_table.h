#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

//---------------------------------------------- DATA TYPES ---------------------------------

typedef struct number{
    char name[100];
    int value;
} whole;  // for integers

typedef struct symbol{
    char name[100];
    char value;
} symbol;  // for characters

typedef struct real{
    char name[100];
    double value;
} real;  // for float

typedef struct string {
    char name[100];
    char value[400];
} string;  // for strings

typedef struct boolean {
    char name[100];
    short int value;
} boolVar;  // for boolean

#define bool boolVar

//---------------------------------------------- SYMBOL TABLE ---------------------------------

typedef struct SymbolTable {
    whole num[100];     // all whole [int] variables
    int whole_count;

    symbol chara[100];  // all symbol [char] variables
    int symbol_count;

    real decimal[100];  // all real [float] variables
    int real_count;

    string str[100];    // all string [char str[]] variables
    int string_count;

    bool truth[100];    // all bool [true | false] variables
    int bool_count;
} SymbolTable;  // holds every variable of the program in one place

int variable_exists(char *name, SymbolTable *table);  // Function to check if the variable name already exists or not

#endif