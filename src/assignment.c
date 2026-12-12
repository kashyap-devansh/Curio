#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "assignment.h"
#include "symbol_table.h"
#include "tokenizer.h"
#include "error.h"
#include "interpreter.h"

assign_check_list is_literal_assignment(const TokenList *tokens) {
    
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    if(tokens->token[4].type != TOK_END) {
        return ASSIGN_NOT;
    }

    TokenType t = tokens->token[3].type;

    if(t == TOK_NUMBER || t == TOK_STRING || t == TOK_CHAR || t == TOK_TRUE || t == TOK_FALSE) {
        return ASSIGN_OK;
    }

    return ASSIGN_NOT;
}

assign_check_list is_variable_copy(const TokenList *tokens) {
    
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    if(tokens->token[4].type != TOK_END) {
        return ASSIGN_NOT;
    }

    TokenType t = tokens->token[3].type;

    if(t == TOK_IDENTIFIER) {
        return ASSIGN_OK;
    }

    return ASSIGN_NOT;
}

assign_check_list is_literal_arithmetic_exp(const TokenList *tokens) {
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    TokenType left = tokens->token[3].type;
    TokenType op = tokens->token[4].type;
    TokenType right = tokens->token[5].type;

    if( !(op == TOK_PLUS || op == TOK_MINUS || op == TOK_STAR || op == TOK_SLASH || op == TOK_MODULO)) {
        return ASSIGN_NOT;
    }

    if(left != right) {
        return ASSIGN_NOT;
    }

    switch(left) {
        case TOK_NUMBER : return ASSIGN_OK;
        case TOK_STRING : return ASSIGN_OK;
        case TOK_CHAR : return ASSIGN_OK;
        default : return ASSIGN_NOT;
    }

    return ASSIGN_NOT;
}

assign_check_list is_arithmetic_exp_copy(const TokenList *tokens) {
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    TokenType left = tokens->token[3].type;
    TokenType op = tokens->token[4].type;
    TokenType right = tokens->token[5].type;

    if( !(op == TOK_PLUS || op == TOK_MINUS || op == TOK_STAR || op == TOK_SLASH || op == TOK_MODULO)) {
        return ASSIGN_NOT;
    }

    if(left == TOK_IDENTIFIER && right == TOK_IDENTIFIER) {
        return ASSIGN_OK;
    }

    return ASSIGN_NOT;
}

assign_check_list is_mixed_arthmetic_exp(const TokenList *tokens) {
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    TokenType left = tokens->token[3].type;
    TokenType op = tokens->token[4].type;
    TokenType right = tokens->token[5].type;

    if( !(op == TOK_PLUS || op == TOK_MINUS || op == TOK_STAR || op == TOK_SLASH || op == TOK_MODULO)) {
        return ASSIGN_NOT;
    }

    int left_ok = (left == TOK_IDENTIFIER || left == TOK_NUMBER || left == TOK_STRING || left == TOK_CHAR);
    int right_ok = (right == TOK_IDENTIFIER || right == TOK_NUMBER || left == TOK_STRING || right == TOK_CHAR);

    if(left_ok && right_ok) {
        return ASSIGN_OK;
    }
    else {
        return ASSIGN_NOT;
    }
}

assign_check_list is_variable_comparison_exp(const TokenList *tokens) {
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    TokenType left = tokens->token[3].type;
    TokenType op = tokens->token[4].type;
    TokenType right = tokens->token[5].type;

    if( !(op == TOK_EQUAL_EQUAL || op == TOK_NOT_EQUAL || op == TOK_GREATER || op == TOK_LESS || op == TOK_GREATER_EQUAL || op == TOK_LESS_EQUAL)) {
        return ASSIGN_NOT;
    }

    int left_ok = (left == TOK_IDENTIFIER || left == TOK_NUMBER || left == TOK_STRING || left == TOK_CHAR);
    int right_ok = (right == TOK_IDENTIFIER || right == TOK_NUMBER || right == TOK_STRING || right == TOK_CHAR);
    
    if(left_ok && right_ok) {
        return ASSIGN_OK;
    }
    else {
        return ASSIGN_NOT;
    }
}

assign_check_list is_logical_exp(const TokenList *tokens) {
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    TokenType left = tokens->token[3].type;
    TokenType op = tokens->token[4].type;
    TokenType right = tokens->token[5].type;

    if( !(op == TOK_AND || op == TOK_OR)) {
        return ASSIGN_NOT;
    }

    int left_ok = (left == TOK_IDENTIFIER || left == TOK_NUMBER || left == TOK_STRING || left == TOK_CHAR);
    int right_ok = (right == TOK_IDENTIFIER || right == TOK_NUMBER || right == TOK_STRING || right == TOK_CHAR);
    
    if(left_ok && right_ok) {
        return ASSIGN_OK;
    }
    else {
        return ASSIGN_NOT;
    }
}

assign_check_list is_not_exp(const TokenList *tokens) {

    if(tokens->count != 6) {
        return ASSIGN_NOT;
    }

    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    if(tokens->token[5].type != TOK_END) {
        return ASSIGN_NOT;
    }

    TokenType t = tokens->token[3].type;
    TokenType test = tokens->token[4].type;

    if(t != TOK_NOT) {
        return ASSIGN_NOT;
    }

    if(test == TOK_IDENTIFIER || test == TOK_NUMBER || test == TOK_CHAR || test == TOK_STRING) {
        return ASSIGN_OK;
    } 

    return ASSIGN_NOT;
}

void assign_literal(Token varToken, Token valueToken, SymbolTable *table, int line_number) {

    if(!variable_exists(varToken.text, table)) {
        error_ez(E_NAME_NOT_DEFINED, line_number, varToken.text, "\0", '\0');
        exit(1);
    }

    Variable *var = find_variable(table, varToken.text);

    if(var->type == TOK_WHOLE) {
        if(valueToken.type == TOK_NUMBER) { var->value.whole = atoi(valueToken.text); return; }
        if(valueToken.type == TOK_CHAR) { var->value.whole = (int)valueToken.text[0]; return; }

        error_ez(E_TYPE_ASSIGN_WHOLE, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }

    if(var->type == TOK_REAL) {
        if(valueToken.type == TOK_NUMBER) { var->value.real = atof(valueToken.text); return; }
        if(valueToken.type == TOK_CHAR) { var->value.real = (double)valueToken.text[0]; return; }

        error_ez(E_TYPE_ASSIGN_REAL, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }

    if(var->type == TOK_SYMBOL) {
        if(valueToken.type == TOK_CHAR) { var->value.symbol = valueToken.text[0]; return; }
        if(valueToken.type == TOK_NUMBER) { var->value.symbol = (char)atoi(valueToken.text); return; }

        error_ez(E_TYPE_ASSIGN_SYMBOL, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }

    if(var->type == TOK_STRING_TYPE) {

        if(valueToken.type == TOK_STRING) {
            strcpy(var->value.string, valueToken.text);
            return;
        }

        error_ez(E_TYPE_ASSIGN_STRING, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }

    if(var->type == TOK_BOOL) {

        if(valueToken.type == TOK_TRUE) {
            var->value.boolean = 1;
            return;
        }

        if(valueToken.type == TOK_FALSE) {
            var->value.boolean = 0;
            return;
        }

        error_ez(E_TYPE_ASSIGN_BOOL, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }
}

void assign_copy(Token varToken, Token valueToken, SymbolTable *table, int line_number) {

    if(!variable_exists(varToken.text, table)) {
        error_ez(E_NAME_NOT_DEFINED, line_number, varToken.text, "\0", '\0');
        exit(1);
    }

    if(!variable_exists(valueToken.text, table)) {
        error_ez(E_NAME_NOT_FOUND_VALUE, line_number, valueToken.text, "\0", '\0');
        exit(1);
    }

    int whole_found = 0, real_found = 0, symbol_found = 0, string_found = 0, bool_found = 0;

    Variable *dst = find_variable(table, varToken.text);
    Variable *src = find_variable(table, valueToken.text);

    if(dst->type == TOK_WHOLE) {

        if(src->type == TOK_WHOLE) {
            dst->value.whole = src->value.whole;
            return;
        }

        if(src->type == TOK_REAL) {
            dst->value.whole = (int)src->value.real;
            return;
        }

        error_ez(E_TYPE_ASSIGN_WHOLE, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }

    if(dst->type == TOK_REAL) {

        if(src->type == TOK_REAL) {
            dst->value.real = src->value.real;
            return;
        }

        if(src->type == TOK_WHOLE) {
            dst->value.real = (double)src->value.whole;
            return;
        }

        error_ez(E_TYPE_ASSIGN_REAL, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }

    if(dst->type == TOK_SYMBOL) {

        if(src->type == TOK_SYMBOL) {
            dst->value.symbol = src->value.symbol;
            return;
        }

        error_ez(E_TYPE_ASSIGN_SYMBOL, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }

    if(dst->type == TOK_STRING_TYPE) {

        if(src->type == TOK_STRING_TYPE) {
            strcpy(dst->value.string, src->value.string);
            return;
        }

        error_ez(E_TYPE_ASSIGN_STRING, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }

    if(dst->type == TOK_BOOL) {

        if(src->type == TOK_BOOL) {
            dst->value.boolean = src->value.boolean;
            return;
        }

        error_ez(E_TYPE_ASSIGN_BOOL, line_number, valueToken.text, varToken.text, '\0');
        exit(1);
    }
}

void assign_literal_arithemitic_exp(Token varToken, Token left, Token op, Token right, SymbolTable *table, int line_number) {

    Variable *var = find_variable(table, varToken.text);

    if(var != NULL && var->type == TOK_WHOLE) {
        int v1 = 0, v2 = 0;

        if(left.type == TOK_NUMBER) v1 = atoi(left.text);
        else if(left.type == TOK_CHAR) v1 = (int)left.text[0];

        if(right.type == TOK_NUMBER) v2 = atoi(right.text);
        else if(right.type == TOK_CHAR) v2 = (int)right.text[0];

        switch(op.type) {
            case TOK_PLUS : var->value.whole = v1 + v2; return;
            case TOK_MINUS : var->value.whole = v1 - v2; return;
            case TOK_STAR : var->value.whole = v1 * v2; return;
            case TOK_SLASH : {
                if(v2 == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                var->value.whole = v1 / v2;
                return;
            }
            case TOK_MODULO : {
                if(v2 == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                var->value.whole = v1 % v2;
                return;
            }
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, op.text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }
    if(var != NULL && var->type == TOK_REAL) {
        double v1 = 0.0, v2 = 0.0;

        if(left.type == TOK_NUMBER) v1 = atof(left.text);
        else if(left.type == TOK_CHAR) v1 = (double)left.text[0];

        if(right.type == TOK_NUMBER) v2 = atof(right.text);
        else if(right.type == TOK_CHAR) v2 = (double)right.text[0];

        switch(op.type) {
            case TOK_PLUS : var->value.real = v1 + v2; return;
            case TOK_MINUS : var->value.real = v1 - v2; return;
            case TOK_STAR : var->value.real = v1 * v2; return;
            case TOK_SLASH : {
                if(v2 == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                var->value.real = v1 / v2;
                return;
            }
            case TOK_MODULO : error_ez(E_TYPE_REAL_MODULO, line_number, "\0", "\0", '\0'); exit(1);
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, op.text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }
    if(var != NULL && var->type == TOK_SYMBOL) {
        int v1 = 0, v2 = 0;

        if(left.type == TOK_CHAR) v1 = (unsigned char)left.text[0];
        else if(left.type == TOK_NUMBER) v1 = (unsigned char)atoi(left.text);

        if(right.type == TOK_CHAR) v2 = (unsigned char)right.text[0];
        else if(right.type == TOK_NUMBER) v2 = (unsigned char)atoi(right.text);

        unsigned char result;

        switch(op.type) {
            case TOK_PLUS : result = (unsigned char)(v1 + v2); break;
            case TOK_MINUS : result = (unsigned char)(v1 - v2); break;
            case TOK_STAR : result = (unsigned char)(v1 * v2); break;
            case TOK_SLASH : {
                if(v2 == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                result = (unsigned char)(v1 / v2);
                break;
            }
            case TOK_MODULO : {
                if(v2 == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                result = (unsigned char)(v1 % v2);
                break;
            }
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, op.text, "\0", '\0');
                exit(1);
            }
        }

        var->value.symbol = (char)result;

        return;
    }

    if(var != NULL && var->type == TOK_STRING_TYPE) {

        switch(op.type) {
            case TOK_PLUS : {

                if(strlen(left.text) + strlen(right.text) + 1 > sizeof(var->value.string)) {
                    error_ez(E_RUNTIME_STRING_OVERFLOW, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                strcpy(var->value.string, left.text);
                strcat(var->value.string, right.text);
                return;
            }
            case TOK_MINUS : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_STAR : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_SLASH : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_MODULO : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, op.text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }
    error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
    exit(1);
}

void assign_variable_arithemitic_exp(Token varToken, Token left, Token op, Token right, SymbolTable *table, int line_number) {

    if( is_bool_variable(left.text, table) || is_bool_variable(right.text, table)) {
        error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
        exit(1);
    }

    Variable *var = find_variable(table, varToken.text);

    if(var != NULL && var->type == TOK_WHOLE) {

        double v1 = 0.0, v2 = 0.0;

        if(left.type == TOK_NUMBER) {
            v1 = atof(left.text);
        }
        else {
            v1 = get_value(left.text, table, line_number);
        }

        if(right.type == TOK_NUMBER) {
            v2 = atof(right.text);
        }
        else {
            v2 = get_value(right.text, table, line_number);
        }

        switch (op.type) {
            case TOK_PLUS : var->value.whole = (int)(v1 + v2); break;
            case TOK_MINUS : var->value.whole = (int)(v1 - v2); break;
            case TOK_STAR : var->value.whole = (int)(v1 * v2); break;
            case TOK_SLASH : {
                if(v2 == 0.0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                var->value.whole = (int)(v1 / v2);
                break;}
            case TOK_MODULO : {
                if(v2 == 0.0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                int a = (int)v1;
                int b = (int)v2;

                var->value.whole = a % b;
                break;
            }
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, op.text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }

    if(var != NULL && var->type == TOK_REAL) {

        double v1 = 0.0, v2 = 0.0;

        if(left.type == TOK_NUMBER) {
            v1 = atof(left.text);
        }
        else {
            v1 = get_value(left.text, table, line_number);
        }

        if(right.type == TOK_NUMBER) {
            v2 = atof(right.text);
        }
        else {
            v2 = get_value(right.text, table, line_number);
        }

        switch (op.type) {
            case TOK_PLUS : var->value.real = v1 + v2; break;
            case TOK_MINUS : var->value.real = v1 - v2; break;
            case TOK_STAR : var->value.real = v1 * v2; break;
            case TOK_SLASH : {
                if(v2 == 0.0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                var->value.real = v1 / v2;
                break;
            }
            case TOK_MODULO : error_ez(E_TYPE_REAL_MODULO, line_number, "\0", "\0", '\0'); exit(1);
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, op.text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }

    if(var != NULL && var->type == TOK_SYMBOL) {
        int v1 = 0, v2 = 0;

        if(left.type == TOK_CHAR) {
            v1 = (unsigned char)left.text[0];
        }
        else {
            v1 = (unsigned char)get_char_value(left, table, line_number);
        }

        if(right.type == TOK_CHAR) {
            v2 = (unsigned char)right.text[0];
        }
        else {
            v2 = (unsigned char)get_char_value(right, table, line_number);
        }

        unsigned char result;

        switch(op.type) {
            case TOK_PLUS : result = (unsigned char)(v1 + v2); break;
            case TOK_MINUS : result = (unsigned char)(v1 - v2); break;
            case TOK_STAR : result = (unsigned char)(v1 * v2); break;
            case TOK_SLASH : {
                if(v2 == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                result = (unsigned char)(v1 / v2);
                break;
            }
            case TOK_MODULO : {
                if(v2 == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                result = (unsigned char)(v1 % v2);
                break;
            }
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, op.text, "\0", '\0');
                exit(1);
            }
        }

        var->value.symbol = (char)result;

        return;
    }

    char *v1 = NULL;
    char *v2 = NULL;

    if(left.type == TOK_STRING) {
        v1 = left.text;
    }
    else {
        v1 = get_string_value(left, table, line_number);
    }

    if(right.type == TOK_STRING) {
        v2 = right.text;
    }
    else {
        v2 = get_string_value(right, table, line_number);
    }

    if(strlen(v1) + strlen(v2) + 1 > sizeof(var->value.string)) {
        error_ez(E_RUNTIME_STRING_OVERFLOW, line_number, "\0", "\0", '\0');
        exit(1);
    }

    if(var != NULL && var->type == TOK_STRING_TYPE) {

        switch(op.type) {
            case TOK_PLUS : {
                char joined[sizeof(var->value.string)];

                strcpy(joined, v1);
                strcat(joined, v2);
                strcpy(var->value.string, joined);
                return;
            }
            case TOK_MINUS : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_STAR : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_SLASH : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_MODULO : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, op.text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }
}

void assign_variable_comparison(Token varToken, Token left, Token op, Token right, SymbolTable *table, int line_number) {

    double v1 = 0.0, v2 = 0.0;
    char *s1 = NULL, *s2 = NULL;

    get_variable_value(&left, &right, &v1, &v2, &s1, &s2, table, line_number);

    Variable *var = find_variable(table, varToken.text);

    if(var != NULL && var->type == TOK_BOOL) {

        if(s1 && s2) {
            int cmp = strcmp(s1, s2);

            switch(op.type) {
                case TOK_EQUAL_EQUAL : var->value.boolean = (cmp == 0); return;
                case TOK_NOT_EQUAL : var->value.boolean = (cmp != 0); return;
                case TOK_GREATER : var->value.boolean = (cmp > 0);  return;
                case TOK_LESS : var->value.boolean = (cmp < 0);  return;
                case TOK_GREATER_EQUAL : var->value.boolean = (cmp >= 0); return;
                case TOK_LESS_EQUAL : var->value.boolean = (cmp <= 0); return;
                default: error_ez(E_COMPARE_INVALID_OPERATION, line_number,op.text, "\0", '\0'); exit(1);
            }
        }

        if(left.type == TOK_NUMBER || left.type == TOK_CHAR || left.type == TOK_IDENTIFIER) {

            switch(op.type) {
                case TOK_EQUAL_EQUAL : var->value.boolean = (v1 == v2); return;
                case TOK_NOT_EQUAL : var->value.boolean = (v1 != v2); return;
                case TOK_GREATER : var->value.boolean = (v1 > v2); return;
                case TOK_LESS : var->value.boolean = (v1 < v2); return;
                case TOK_GREATER_EQUAL : var->value.boolean = (v1 >= v2); return;
                case TOK_LESS_EQUAL : var->value.boolean = (v1 <= v2); return;
                default : error_ez(E_COMPARE_INVALID_OPERATION, line_number, op.text, "\0", '\0'); exit(1);
            }
        }
    }

    error_ez(E_COMPARE_NON_BOOL_ASSIGN, line_number, "\0", "\0", '\0');
    exit(1);
}

void assign_logical_exp(Token varToken, Token left, Token op, Token right, SymbolTable *table, int line_number) {

    double v1 = 0.0, v2 = 0.0;
    char *s1 = NULL, *s2 = NULL;

    get_variable_value(&left, &right, &v1, &v2, &s1, &s2, table, line_number);

    Variable *var = find_variable(table, varToken.text);

    if(var != NULL && var->type == TOK_BOOL) {

        if(left.type == TOK_NUMBER || left.type == TOK_CHAR || left.type == TOK_IDENTIFIER) {

            switch(op.type) {
                case TOK_AND : var->value.boolean = (v1 && v2); return;
                case TOK_OR : var->value.boolean = (v1 || v2); return;
                default : error_ez(E_LOGICAL_INVALID_OPERATOR, line_number, op.text, NULL, '\0'); exit(1);
            }
        }
        else {
            error_ez(E_LOGICAL_INVALID_OPERAND, line_number, NULL, NULL, '\0');
            exit(1);
        }
    }

    error_ez(E_LOGICAL_BOOL_NOT_DECLARED, line_number, varToken.text, NULL, '\0');
    exit(1);
}

void assign_not(Token varToken, Token right, SymbolTable *table, int line_number) {

    double v1 = 0.0, v2 = 0.0;
    char *s1 = NULL, *s2 = NULL;
    Token fake = {0};
    int found = 0;

    get_variable_value(&right, &fake, &v1, &v2, &s1, &s2, table, line_number);

    Variable *var = find_variable(table, varToken.text);

    if(var != NULL && var->type == TOK_BOOL) {

        found = 1;

        Variable *src = find_variable(table, right.text);

        if(src != NULL && src->type == TOK_STRING_TYPE) {
            var->value.boolean = !(strlen(src->value.string) > 0);
            return;
        }

        if(right.type == TOK_STRING) {
            var->value.boolean = !(strlen(right.text) > 0);
            return;
        }

        if(right.type == TOK_NUMBER || right.type == TOK_CHAR || right.type == TOK_IDENTIFIER) {
            var->value.boolean = !(v1 != 0);
            return;
        }

        error_ez(E_TYPE_ASSIGN_BOOL, line_number, right.text, varToken.text, '\0');
        exit(1);

    }

    if(!found) {
        error_ez(E_NAME_NOT_DEFINED, line_number, varToken.text, NULL, '\0');
        exit(1);
    }
}

void get_variable_value(Token *left, Token *right, double *v1, double *v2, char **s1, char **s2, SymbolTable *table, int line_number) {
    TokenType left_type = left->type;
    TokenType right_type = right->type;

    if(left_type == TOK_NUMBER) {
        *v1 = atof(left->text);
        *s1 = NULL;
    }

    if(left_type == TOK_CHAR) {
        *v1 = (double)left->text[0];
        *s1 = NULL;
    }

    if(left_type == TOK_STRING) {
        *s1 = left->text;
    }

    if(left_type == TOK_IDENTIFIER) {

        Variable *var = find_variable(table, left->text);

        if(var != NULL) {
            switch(var->type) {
                case TOK_WHOLE : *v1 = var->value.whole; *s1 = NULL; break;
                case TOK_REAL : *v1 = var->value.real; *s1 = NULL; break;
                case TOK_SYMBOL : *v1 = var->value.symbol; *s1 = NULL; break;
                case TOK_STRING_TYPE : *s1 = var->value.string; break;
                default : break;
            }
        }

        // error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, line_number, left->text, "\0", '\0');
        // exit(1);
    }

    if(right_type == TOK_NUMBER) {
        *v2 = atof(right->text);
        *s2 = NULL;
    }

    if(right_type == TOK_CHAR) {
        *v2 = (double)right->text[0];
        *s2 = NULL;
    }

    if(right_type == TOK_STRING) {
        *s2 = right->text;
    }

    if(right_type == TOK_IDENTIFIER) {

        Variable *var = find_variable(table, right->text);

        if(var != NULL) {
            switch(var->type) {
                case TOK_WHOLE : *v2 = var->value.whole; *s2 = NULL; break;
                case TOK_REAL : *v2 = var->value.real; *s2 = NULL; break;
                case TOK_SYMBOL : *v2 = var->value.symbol; *s2 = NULL; break;
                case TOK_STRING_TYPE : *s2 = var->value.string; break;
                default : break;
            }
        }

        // error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, line_number, right->text, "\0", '\0');
        // exit(1);
    }
}

int is_bool_variable(char *name, SymbolTable *table) {
    Variable *var = find_variable(table, name);

    if(var != NULL && var->type == TOK_BOOL) {
        return 1;
    }
    return 0;
}