#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "interpreter.h"
#include "symbol_table.h"
#include "tokenizer.h"
#include "assignment.h"
#include "error.h"
#include "control_flow.h"
#include "parser.h"

typedef struct Escape {
    char *token;
    char *replace;
    int toklen;
} escape;

escape esc[] = {
    {"<nl>", "\n", 4},
    {"<tab>", "\t", 5},
    {"<qt>", "\"", 4},
    {"<lb>", "{", 4},
    {"<rb>", "}", 4},
    {"<sqt>", "'", 5},
    {"<bs>", "\\", 4}
};

int ESC_COUNT = sizeof(esc) / sizeof(esc[0]);

escape esc_literal[] = {
    {"<nl>", "<nl>", 4},
    {"<tab>", "<tab>", 5},
    {"<qt>", "<qt>", 4},
    {"<lb>", "<lb>", 4},
    {"<rb>", "<rb>", 4},
    {"<sqt>", "<sqt>", 5},
    {"<bs>", "<bs>", 4}
};

int ESC_LITERAL_COUNT = sizeof(esc_literal) / sizeof(esc_literal[0]);

char *operators[] = {"+", "-", "*", "/", "%", "="}; 

//------------------------------------------ CORE STATEMENTS FUNCTIONS ------------------------------------------

// Function to Dispatch execution based on the first token
void interpret(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    switch(tokens->token[0].type) {
        case TOK_MAKE : make_ez(tokens, ctx->line_number, table); return;
        case TOK_SET : set_ez(tokens, ctx->line_number, table); return;
        case TOK_TAKE : take_ez(tokens, ctx->line_number, table); return;
        case TOK_PRINT : print_ez(tokens, ctx->line_number, table); return;
        case TOK_IF : if_ez(tokens, ctx, table); return;
        case TOK_ELSE : skip_until_endif(ctx); return;
        case TOK_WHILE_LOOP : while_ez(tokens, ctx, table); return;
        case TOK_REPEAT_LOOP : repeat_ez(tokens, ctx, table); return;
        default : break;        // other lines (blank lines, comments, ...) do nothing
    }
}

// Function to Make [declare] the variables
void make_ez(const TokenList *tokens, int line_number, SymbolTable *table) {

    if(tokens->count < 3) {
        error_ez(E_SYNTAX_MAKE_INCOMPLETE, line_number, "\0", "\0", '\0');
        exit(1);
    }

    const Token *data_type = &tokens->token[1];
    const Token *name = &tokens->token[2];

    if(name->type != TOK_IDENTIFIER) {      // make whole if, make whole 5, make whole "x"
        error_ez(E_NAME_INVALID, line_number, name->text, "\0", '\0');
        exit(1);
    }

    if(variable_exists(name->text, table)) {
        error_ez(E_NAME_ALREADY_EXISTS, line_number, name->text, "\0", '\0');
        exit(1);
    }

    TokenType type = data_type->type;

    if(type != TOK_WHOLE && type != TOK_REAL && type != TOK_SYMBOL && type != TOK_STRING_TYPE && type != TOK_BOOL) {
        error_ez(E_SYNTAX_UNKNOWN_TYPE, line_number, data_type->text, "\0", '\0');
        exit(1);
    }

    if(add_variable(table, name->text, type) == NULL) {
        error_ez(E_RUNTIME_TOO_MANY_VARIABLES, line_number, NULL, NULL, '\0');
        exit(1); // table is full 
    }
}

// Function to Set [assign] the value for variables
void set_ez(const TokenList *tokens, int line_number, SymbolTable *table) {

    if (tokens->token[2].type != TOK_EQUAL) {
        error_ez(E_SYNTAX_MISSING_EQUAL, line_number, tokens->token[1].text, "\0", '\0');
        exit(1);
    }

    if(tokens->count < 5) {
        error_ez(E_SYNTAX_SET_INCOMPLETE, line_number, "\0", "\0", '\0');
        exit(1);
    }
    
    // set_kind was found once by find_set_kind when the program was loaded, so the checks don't run again here
    switch(tokens->set_kind) {
        case SET_COPY : assign_copy(&tokens->token[1], &tokens->token[3], table, line_number); return;
        case SET_LITERAL : assign_literal(&tokens->token[1], &tokens->token[3], table, line_number); return;
        case SET_NOT : assign_not(&tokens->token[1], &tokens->token[4], table, line_number); return;
        case SET_NEGATE : assign_negate(&tokens->token[1], &tokens->token[4], table, line_number); return;
        case SET_VARIABLE_ARITHMETIC : assign_variable_arithemitic_exp(&tokens->token[1], &tokens->token[3], &tokens->token[4], &tokens->token[5], table, line_number); return;
        case SET_LITERAL_ARITHMETIC : assign_literal_arithemitic_exp(&tokens->token[1], &tokens->token[3], &tokens->token[4], &tokens->token[5], table, line_number); return;
        case SET_COMPARISON : assign_variable_comparison(&tokens->token[1], &tokens->token[3], &tokens->token[4], &tokens->token[5], table, line_number); return;
        case SET_LOGICAL : assign_logical_exp(&tokens->token[1], &tokens->token[3], &tokens->token[4], &tokens->token[5], table, line_number); return;
        case SET_EXPRESSION : assign_expression(&tokens->token[1], tokens->expression, table, line_number); return;
        default : break;
    }

    error_ez(E_SYNTAX_COMPLEX_EXPRESSION, line_number, "\0", "\0", '\0');
    exit(1);
} 

// 1 if the text inside { } is only a name (letters, digits, '_'), 0 if it is something else like a + 1
int is_plain_name(const char *text) {
    if(text[0] == '\0') return 0;

    for(int i = 0; text[i] != '\0'; i++) {
        if(!isalnum((unsigned char)text[i]) && text[i] != '_') return 0;
    }

    return 1;
}

// print "{a + 1}": tokenizes, parses and calculates the text inside { }, then prints the result
void print_expression(const char *expression_text, SymbolTable *table, int line_number) {
    TokenList expression_tokens = tokenize_line(expression_text, line_number);
    Expression expression;

    parse_expression(&expression_tokens, &expression, 0, TOK_END, line_number);    // the whole text inside { } is the expression

    if(is_string_node(&expression, expression.root, table)) {       // {s + t}
        char text[MAX_STRING_SIZE];

        evaluate_string_node(&expression, expression.root, table, text, line_number);
        printf("%s", text);
        return;
    }

    // normal math, like a real variable: {7 / 2} is 3.5, and % works on whole values: {a % 2}
    double value = evaluate_node(&expression, expression.root, TOK_BOOL, table, line_number);

    if(is_bool_node(&expression, expression.root, table)) {         // {a > 5 && b}
        if(value != 0) printf("true");
        else printf("false");
        return;
    }

    if(value > -2147483648.0 && value < 2147483648.0 && value == (int)value) {
        printf("%d", (int)value);       // a whole result: {a + 1} prints 5, not 5.0
        return;
    }

    printf("%g", value);                // like a real variable: {r * 2} prints 5.5
}

// Functions to Take [Input] from the user [scanf -----> take]
void take_ez(const TokenList *tokens, int line_number, SymbolTable *table) {

    if(tokens->count < 3) {
        error_ez(E_SYNTAX_TAKE_INCOMPLETE, line_number, "\0", "\0", '\0');
        exit(1);
    }

    const Token *data_type = &tokens->token[1];
    const Token *name = &tokens->token[2];

    Variable *variable = find_token_variable(table, name);

    if(variable == NULL) {
        error_ez(E_NAME_NOT_DEFINED_TAKE, line_number, "\0", "\0", '\0');
        exit(1);
    }

    if(variable->type != data_type->type) {
        error_ez(E_TYPE_INVALID_TAKE, line_number, "\0", "\0", '\0');
        return;
    }

    switch(variable->type) {
        case TOK_WHOLE: scanf("%d", &variable->value.whole); return;
        case TOK_SYMBOL: scanf(" %c", &variable->value.symbol); return;
        case TOK_REAL: scanf("%lf", &variable->value.real); return;
        case TOK_BOOL: scanf("%hd", &variable->value.boolean); return;
        case TOK_STRING_TYPE: {
            int next_char = getchar();
            if(next_char != '\n' && next_char != EOF) {
                ungetc(next_char, stdin);
            }

            fgets(variable->value.string, sizeof(variable->value.string), stdin);
            variable->value.string[strcspn(variable->value.string, "\n")] = '\0';
            return;
        }
        default: break;
    }

    error_ez(E_TYPE_INVALID_TAKE, line_number ,"\0", "\0", '\0');
}

// Function to Print [printf -----> print]
void print_ez(const TokenList *tokens, int line_number, SymbolTable *table) {
    if(tokens->count < 2) {
        error_ez(E_SYNTAX_PRINT_MISSING_ARG, line_number, "\0", "\0", '\0');
        exit(1);
    }

    const Token *text_token = &tokens->token[1];

    char text[500];
    strcpy(text, text_token->text);


    int position = 0;

    // Parse and print text, replacing {variable} with values
    while(text[position] != '\0') {

        if(text[position] == '\\') {
            position++;

            int matched = 0;
            for(int escape_index = 0; escape_index < ESC_LITERAL_COUNT; escape_index++) {
                if(strncmp(&text[position], esc_literal[escape_index].token, esc_literal[escape_index].toklen) == 0) {
                    printf("%s", esc_literal[escape_index].replace);
                    position += esc_literal[escape_index].toklen;
                    matched = 1;
                    break;
                }
            }

            if(matched) {
                continue;
            }

            printf("\\%c", text[position]);
            position++;
            continue;
        }

        if(text[position] == '<') {
            int matched = 0;
            for(int escape_index = 0; escape_index < ESC_COUNT; escape_index++) {
                if(strncmp(&text[position], esc[escape_index].token, esc[escape_index].toklen) == 0) {
                    printf("%s", esc[escape_index].replace);
                    position += esc[escape_index].toklen;
                    matched = 1;
                    break;
                }
            }

            if(matched) {
                continue;
            }
        }

        //----- Extract variable name -----
        if(text[position] == '{') {
            position++;

            char variable_name[100];
            int name_length = 0;

            while(text[position] != '}' && text[position] != '\0') {
                variable_name[name_length++] = text[position++];
            }
            variable_name[name_length] = '\0';

            if(text[position] == '}') {
                position++;
            }

            Variable *variable = find_variable(table, variable_name);

            if(variable == NULL && !is_plain_name(variable_name)) {     // not a name: {a + 1}, {s + t}, {a > 5 && b}
                print_expression(variable_name, table, line_number);
                continue;
            }

            if(variable == NULL) {
                error_ez(E_NAME_NOT_FOUND_PRINT, line_number, variable_name, "\0", '\0');
                exit(1);
            }

            switch(variable->type) {
                case TOK_WHOLE: printf("%d", variable->value.whole); break;
                case TOK_SYMBOL: printf("%c", variable->value.symbol); break;
                case TOK_REAL: printf("%g", variable->value.real); break;
                case TOK_STRING_TYPE: printf("%s", variable->value.string); break;
                case TOK_BOOL: printf("%s", variable->value.boolean ? "true" : "false"); break;
                default: break;
            }

            continue;
        }

        printf("%c", text[position]);
        position++;
    }   
}


//------------------------------------------ CONTROL FLOW FUNCTIONS ------------------------------------------

// Function to Dispatch different If statements
void if_ez(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    if(tokens->expression != NULL) {        // a longer condition: the parser built a tree for it when the program was loaded
        handle_expression_if(tokens, ctx, table);
        return;
    }

    if(tokens->count < 3) {
       error_ez(E_SYNTAX_IF_INCOMPLETE, ctx->line_number, NULL, NULL, '\0');
        exit(1);
    }

    if(tokens->count == 4) {
        handle_bool_if(tokens, ctx, table);
    }
    else if(tokens->count == 6) {

        if(tokens->token[2].type == TOK_AND || tokens->token[2].type == TOK_OR) {
            handle_bool_if(tokens, ctx, table);
        }
        else handle_comparison_if(tokens, ctx, table);
    }
    else if(tokens->count == 10) {
        handle_logical_if(tokens, ctx, table);
    }
    else {
        error_ez(E_SYNTAX_IF_INVALID_STRUCTURE, ctx->line_number, "\0", "\0", '\0');
        exit(1);
    }
}

// Function to Dispatch different While statements
void while_ez(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    if(tokens->expression != NULL) {        // a longer condition: the parser built a tree for it when the program was loaded
        handle_expression_while(tokens, ctx, table);
        return;
    }

    if(tokens->count < 3) { error_ez(E_SYNTAX_WHILE_INCOMPLETE, ctx->line_number, NULL, NULL, '\0'); exit(1); }

    if(tokens->count == 4) { handle_bool_while(tokens, ctx, table); }
    else if(tokens->count == 6) {
        int comparison_op = (tokens->token[2].type == TOK_EQUAL_EQUAL || tokens->token[2].type == TOK_NOT_EQUAL || tokens->token[2].type == TOK_GREATER || tokens->token[2].type == TOK_LESS || tokens->token[2].type == TOK_GREATER_EQUAL || tokens->token[2].type == TOK_LESS_EQUAL);

        if(tokens->token[2].type == TOK_AND || tokens->token[2].type == TOK_OR) {
            handle_bool_while(tokens, ctx, table);
        }
        else if(comparison_op) {
            handle_comparsion_while(tokens, ctx, table);
        }
        else { error_ez(E_SYNTAX_WHILE_INVALID_CONDITION, ctx->line_number, NULL, NULL, '\0'); exit(1); }
    }
    else if(tokens->count == 10) {handle_logical_while(tokens, ctx, table); }
    else { error_ez(E_SYNTAX_WHILE_INVALID_STRUCTURE, ctx->line_number, "\0", "\0", '\0'); exit(1); }
}

// Function to Dispatch different Repeat statements
void repeat_ez(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    if(tokens->expression != NULL) {        // a longer condition: the parser built a tree for it when the program was loaded
        handle_expression_repeat(tokens, ctx, table);
        return;
    }

    if(tokens->count < 3) { error_ez(E_SYNTAX_REPEAT_INCOMPLETE, ctx->line_number, NULL, NULL, '\0'); exit(1); }

    if(tokens->count == 4) { handle_simple_repeat(tokens, ctx, table); }
    else if(tokens->count == 6) {
        int arthmetic_op = (tokens->token[2].type == TOK_PLUS || tokens->token[2].type == TOK_MINUS || tokens->token[2].type == TOK_STAR || tokens->token[2].type == TOK_SLASH || tokens->token[2].type == TOK_MODULO);

        if(!arthmetic_op) { error_ez(E_SYNTAX_REPEAT_INVALID_EXPRESSION, ctx->line_number, NULL, NULL, '\0'); exit(1); }
        handle_arthmetic_repeat(tokens, ctx, table);
    }
    else { error_ez(E_SYNTAX_REPEAT_INVALID_STRUCTURE, ctx->line_number, "\0", "\0", '\0'); exit(1); }
}


//------------------------------------------ HELPER FUNCTIONS ------------------------------------------

// The 3 functions below get a variable that was already found with find_variable, so they don't search for it again

double get_value(Variable *variable, const char *name, int line_number) {

    if(variable != NULL) {
        if(variable->type == TOK_WHOLE) return (double)variable->value.whole;
        if(variable->type == TOK_REAL) return variable->value.real;

        if(variable->type == TOK_BOOL) {
            error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
            exit(1);
        }
    }

    error_ez(E_NAME_NOT_FOUND_VALUE, line_number, name, "\0", '\0');
    exit(1);
}

char get_char_value(Variable *variable, const Token *name_token, int line_number) {

    if(variable != NULL && variable->type == TOK_SYMBOL) {
        return variable->value.symbol;
    }

    error_ez(E_NAME_NOT_DEFINED, line_number, name_token->text, "\0", '\0');
    exit(1);
}

char *get_string_value(Variable *variable, const Token *name_token, int line_number) {

    if(variable != NULL && variable->type == TOK_STRING_TYPE) {
        return variable->value.string;
    }

    error_ez(E_NAME_NOT_DEFINED, line_number, name_token->text, "\0", '\0');
    exit(1);
}
