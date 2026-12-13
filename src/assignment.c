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

    TokenType value_type = tokens->token[3].type;

    if(value_type == TOK_NUMBER || value_type == TOK_STRING || value_type == TOK_CHAR || value_type == TOK_TRUE || value_type == TOK_FALSE) {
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

    TokenType value_type = tokens->token[3].type;

    if(value_type == TOK_IDENTIFIER) {
        return ASSIGN_OK;
    }

    return ASSIGN_NOT;
}

assign_check_list is_literal_arithmetic_exp(const TokenList *tokens) {
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    TokenType left_type = tokens->token[3].type;
    TokenType operator_type = tokens->token[4].type;
    TokenType right_type = tokens->token[5].type;

    if( !(operator_type == TOK_PLUS || operator_type == TOK_MINUS || operator_type == TOK_STAR || operator_type == TOK_SLASH || operator_type == TOK_MODULO)) {
        return ASSIGN_NOT;
    }

    if(left_type != right_type) {
        return ASSIGN_NOT;
    }

    switch(left_type) {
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

    TokenType left_type = tokens->token[3].type;
    TokenType operator_type = tokens->token[4].type;
    TokenType right_type = tokens->token[5].type;

    if( !(operator_type == TOK_PLUS || operator_type == TOK_MINUS || operator_type == TOK_STAR || operator_type == TOK_SLASH || operator_type == TOK_MODULO)) {
        return ASSIGN_NOT;
    }

    if(left_type == TOK_IDENTIFIER && right_type == TOK_IDENTIFIER) {
        return ASSIGN_OK;
    }

    return ASSIGN_NOT;
}

assign_check_list is_mixed_arthmetic_exp(const TokenList *tokens) {
    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    TokenType left_type = tokens->token[3].type;
    TokenType operator_type = tokens->token[4].type;
    TokenType right_type = tokens->token[5].type;

    if( !(operator_type == TOK_PLUS || operator_type == TOK_MINUS || operator_type == TOK_STAR || operator_type == TOK_SLASH || operator_type == TOK_MODULO)) {
        return ASSIGN_NOT;
    }

    int left_ok = (left_type == TOK_IDENTIFIER || left_type == TOK_NUMBER || left_type == TOK_STRING || left_type == TOK_CHAR);
    int right_ok = (right_type == TOK_IDENTIFIER || right_type == TOK_NUMBER || right_type == TOK_STRING || right_type == TOK_CHAR);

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

    TokenType left_type = tokens->token[3].type;
    TokenType operator_type = tokens->token[4].type;
    TokenType right_type = tokens->token[5].type;

    if( !(operator_type == TOK_EQUAL_EQUAL || operator_type == TOK_NOT_EQUAL || operator_type == TOK_GREATER || operator_type == TOK_LESS || operator_type == TOK_GREATER_EQUAL || operator_type == TOK_LESS_EQUAL)) {
        return ASSIGN_NOT;
    }

    int left_ok = (left_type == TOK_IDENTIFIER || left_type == TOK_NUMBER || left_type == TOK_STRING || left_type == TOK_CHAR);
    int right_ok = (right_type == TOK_IDENTIFIER || right_type == TOK_NUMBER || right_type == TOK_STRING || right_type == TOK_CHAR);
    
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

    TokenType left_type = tokens->token[3].type;
    TokenType operator_type = tokens->token[4].type;
    TokenType right_type = tokens->token[5].type;

    if( !(operator_type == TOK_AND || operator_type == TOK_OR)) {
        return ASSIGN_NOT;
    }

    int left_ok = (left_type == TOK_IDENTIFIER || left_type == TOK_NUMBER || left_type == TOK_STRING || left_type == TOK_CHAR);
    int right_ok = (right_type == TOK_IDENTIFIER || right_type == TOK_NUMBER || right_type == TOK_STRING || right_type == TOK_CHAR);
    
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

    TokenType operator_type = tokens->token[3].type;
    TokenType operand_type = tokens->token[4].type;

    if(operator_type != TOK_NOT) {
        return ASSIGN_NOT;
    }

    if(operand_type == TOK_IDENTIFIER || operand_type == TOK_NUMBER || operand_type == TOK_CHAR || operand_type == TOK_STRING) {
        return ASSIGN_OK;
    }

    return ASSIGN_NOT;
}

assign_check_list is_negate_exp(const TokenList *tokens) {

    if(tokens->count != 6) {
        return ASSIGN_NOT;
    }

    if(tokens->token[2].type != TOK_EQUAL) {
        return EQUAL_NOT;
    }

    if(tokens->token[5].type != TOK_END) {
        return ASSIGN_NOT;
    }

    TokenType operator_type = tokens->token[3].type;
    TokenType operand_type = tokens->token[4].type;

    if(operator_type != TOK_MINUS) {
        return ASSIGN_NOT;
    }

    if(operand_type == TOK_IDENTIFIER) {
        return ASSIGN_OK;
    }

    return ASSIGN_NOT;
}

// Runs the checks above in the same order set_ez used to, but only once per line, when the program is loaded
set_kind_list find_set_kind(const TokenList *tokens) {

    if(tokens->count < 5) {
        return SET_COMPLEX;     // set_ez shows the error for this line
    }

    if(tokens->token[2].type != TOK_EQUAL) {
        return SET_COMPLEX;     // set_ez shows the error for this line
    }

    if(is_variable_copy(tokens) == ASSIGN_OK) {
        return SET_COPY;
    }

    if(is_literal_assignment(tokens) == ASSIGN_OK) {
        return SET_LITERAL;
    }

    if(tokens->count == 6 && tokens->token[5].type == TOK_END) {
        if(is_not_exp(tokens) == ASSIGN_OK) {
            return SET_NOT;
        }

        if(is_negate_exp(tokens) == ASSIGN_OK) {
            return SET_NEGATE;
        }
    }

    if(tokens->count == 7 && tokens->token[6].type == TOK_END) {

        if(is_arithmetic_exp_copy(tokens) == ASSIGN_OK) {
            return SET_VARIABLE_ARITHMETIC;
        }

        if(is_literal_arithmetic_exp(tokens) == ASSIGN_OK) {
            return SET_LITERAL_ARITHMETIC;
        }

        if(is_mixed_arthmetic_exp(tokens) == ASSIGN_OK) {
            return SET_VARIABLE_ARITHMETIC;
        }

        if(is_variable_comparison_exp(tokens) == ASSIGN_OK) {
            return SET_COMPARISON;
        }

        if(is_logical_exp(tokens) == ASSIGN_OK) {
            return SET_LOGICAL;
        }
    }

    return SET_EXPRESSION;
}

void assign_literal(const Token *variable_token, const Token *value_token, SymbolTable *table, int line_number) {

    Variable *target = find_token_variable(table, variable_token);

    if(target == NULL) {
        error_ez(E_NAME_NOT_DEFINED, line_number, variable_token->text, "\0", '\0');
        exit(1);
    }

    if(target->type == TOK_WHOLE) {
        if(value_token->type == TOK_NUMBER) { target->value.whole = (int)value_token->number_value; return; }
        if(value_token->type == TOK_CHAR) { target->value.whole = (int)value_token->text[0]; return; }

        error_ez(E_TYPE_ASSIGN_WHOLE, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_REAL) {
        if(value_token->type == TOK_NUMBER) { target->value.real = value_token->number_value; return; }
        if(value_token->type == TOK_CHAR) { target->value.real = (double)value_token->text[0]; return; }

        error_ez(E_TYPE_ASSIGN_REAL, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_SYMBOL) {
        if(value_token->type == TOK_CHAR) { target->value.symbol = value_token->text[0]; return; }
        if(value_token->type == TOK_NUMBER) { target->value.symbol = (char)(int)value_token->number_value; return; }

        error_ez(E_TYPE_ASSIGN_SYMBOL, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_STRING_TYPE) {

        if(value_token->type == TOK_STRING) {
            strcpy(target->value.string, value_token->text);
            return;
        }

        error_ez(E_TYPE_ASSIGN_STRING, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_BOOL) {

        if(value_token->type == TOK_TRUE) {
            target->value.boolean = 1;
            return;
        }

        if(value_token->type == TOK_FALSE) {
            target->value.boolean = 0;
            return;
        }

        error_ez(E_TYPE_ASSIGN_BOOL, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }
}

void assign_copy(const Token *variable_token, const Token *value_token, SymbolTable *table, int line_number) {

    Variable *target = find_token_variable(table, variable_token);

    if(target == NULL) {
        error_ez(E_NAME_NOT_DEFINED, line_number, variable_token->text, "\0", '\0');
        exit(1);
    }

    Variable *source = find_token_variable(table, value_token);

    if(source == NULL) {
        error_ez(E_NAME_NOT_FOUND_VALUE, line_number, value_token->text, "\0", '\0');
        exit(1);
    }

    if(target->type == TOK_WHOLE) {

        if(source->type == TOK_WHOLE) {
            target->value.whole = source->value.whole;
            return;
        }

        if(source->type == TOK_REAL) {
            target->value.whole = (int)source->value.real;
            return;
        }

        error_ez(E_TYPE_ASSIGN_WHOLE, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_REAL) {

        if(source->type == TOK_REAL) {
            target->value.real = source->value.real;
            return;
        }

        if(source->type == TOK_WHOLE) {
            target->value.real = (double)source->value.whole;
            return;
        }

        error_ez(E_TYPE_ASSIGN_REAL, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_SYMBOL) {

        if(source->type == TOK_SYMBOL) {
            target->value.symbol = source->value.symbol;
            return;
        }

        error_ez(E_TYPE_ASSIGN_SYMBOL, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_STRING_TYPE) {

        if(source->type == TOK_STRING_TYPE) {
            strcpy(target->value.string, source->value.string);
            return;
        }

        error_ez(E_TYPE_ASSIGN_STRING, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_BOOL) {

        if(source->type == TOK_BOOL) {
            target->value.boolean = source->value.boolean;
            return;
        }

        error_ez(E_TYPE_ASSIGN_BOOL, line_number, value_token->text, variable_token->text, '\0');
        exit(1);
    }
}

void assign_literal_arithemitic_exp(const Token *variable_token, const Token *left, const Token *operator_token, const Token *right, SymbolTable *table, int line_number) {

    Variable *target = find_token_variable(table, variable_token);

    if(target != NULL && target->type == TOK_WHOLE) {
        int left_value = 0, right_value = 0;

        if(left->type == TOK_NUMBER) left_value = (int)left->number_value;
        else if(left->type == TOK_CHAR) left_value = (int)left->text[0];

        if(right->type == TOK_NUMBER) right_value = (int)right->number_value;
        else if(right->type == TOK_CHAR) right_value = (int)right->text[0];

        switch(operator_token->type) {
            case TOK_PLUS : target->value.whole = left_value + right_value; return;
            case TOK_MINUS : target->value.whole = left_value - right_value; return;
            case TOK_STAR : target->value.whole = left_value * right_value; return;
            case TOK_SLASH : {
                if(right_value == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                target->value.whole = left_value / right_value;
                return;
            }
            case TOK_MODULO : {
                if(right_value == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                target->value.whole = left_value % right_value;
                return;
            }
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, operator_token->text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }
    if(target != NULL && target->type == TOK_REAL) {
        double left_value = 0.0, right_value = 0.0;

        if(left->type == TOK_NUMBER) left_value = left->number_value;
        else if(left->type == TOK_CHAR) left_value = (double)left->text[0];

        if(right->type == TOK_NUMBER) right_value = right->number_value;
        else if(right->type == TOK_CHAR) right_value = (double)right->text[0];

        switch(operator_token->type) {
            case TOK_PLUS : target->value.real = left_value + right_value; return;
            case TOK_MINUS : target->value.real = left_value - right_value; return;
            case TOK_STAR : target->value.real = left_value * right_value; return;
            case TOK_SLASH : {
                if(right_value == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                target->value.real = left_value / right_value;
                return;
            }
            case TOK_MODULO : error_ez(E_TYPE_REAL_MODULO, line_number, "\0", "\0", '\0'); exit(1);
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, operator_token->text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }
    if(target != NULL && target->type == TOK_SYMBOL) {
        int left_value = 0, right_value = 0;

        if(left->type == TOK_CHAR) left_value = (unsigned char)left->text[0];
        else if(left->type == TOK_NUMBER) left_value = (unsigned char)(int)left->number_value;

        if(right->type == TOK_CHAR) right_value = (unsigned char)right->text[0];
        else if(right->type == TOK_NUMBER) right_value = (unsigned char)(int)right->number_value;

        unsigned char result;

        switch(operator_token->type) {
            case TOK_PLUS : result = (unsigned char)(left_value + right_value); break;
            case TOK_MINUS : result = (unsigned char)(left_value - right_value); break;
            case TOK_STAR : result = (unsigned char)(left_value * right_value); break;
            case TOK_SLASH : {
                if(right_value == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                result = (unsigned char)(left_value / right_value);
                break;
            }
            case TOK_MODULO : {
                if(right_value == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                result = (unsigned char)(left_value % right_value);
                break;
            }
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, operator_token->text, "\0", '\0');
                exit(1);
            }
        }

        target->value.symbol = (char)result;

        return;
    }

    if(target != NULL && target->type == TOK_STRING_TYPE) {

        switch(operator_token->type) {
            case TOK_PLUS : {

                if(strlen(left->text) + strlen(right->text) + 1 > sizeof(target->value.string)) {
                    error_ez(E_RUNTIME_STRING_OVERFLOW, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                strcpy(target->value.string, left->text);
                strcat(target->value.string, right->text);
                return;
            }
            case TOK_MINUS : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_STAR : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_SLASH : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_MODULO : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, operator_token->text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }
    error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
    exit(1);
}

void assign_variable_arithemitic_exp(const Token *variable_token, const Token *left, const Token *operator_token, const Token *right, SymbolTable *table, int line_number) {

    Variable *left_variable = NULL;     // variable on the left of the operator, searched only once
    Variable *right_variable = NULL;    // variable on the right of the operator, searched only once

    if(left->type != TOK_NUMBER) {       // a number can never be a variable name, so it is not searched
        left_variable = find_token_variable(table, left);
    }

    if(right->type != TOK_NUMBER) {
        right_variable = find_token_variable(table, right);
    }

    if((left_variable != NULL && left_variable->type == TOK_BOOL) || (right_variable != NULL && right_variable->type == TOK_BOOL)) {
        error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
        exit(1);
    }

    Variable *target = find_token_variable(table, variable_token);

    if(target != NULL && target->type == TOK_WHOLE) {

        double left_value = 0.0, right_value = 0.0;

        if(left->type == TOK_NUMBER) {
            left_value = left->number_value;
        }
        else {
            left_value = get_value(left_variable, left->text, line_number);
        }

        if(right->type == TOK_NUMBER) {
            right_value = right->number_value;
        }
        else {
            right_value = get_value(right_variable, right->text, line_number);
        }

        switch (operator_token->type) {
            case TOK_PLUS : target->value.whole = (int)(left_value + right_value); break;
            case TOK_MINUS : target->value.whole = (int)(left_value - right_value); break;
            case TOK_STAR : target->value.whole = (int)(left_value * right_value); break;
            case TOK_SLASH : {
                if(right_value == 0.0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                target->value.whole = (int)(left_value / right_value);
                break;}
            case TOK_MODULO : {
                if(right_value == 0.0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                int left_whole = (int)left_value;
                int right_whole = (int)right_value;

                target->value.whole = left_whole % right_whole;
                break;
            }
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, operator_token->text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }

    if(target != NULL && target->type == TOK_REAL) {

        double left_value = 0.0, right_value = 0.0;

        if(left->type == TOK_NUMBER) {
            left_value = left->number_value;
        }
        else {
            left_value = get_value(left_variable, left->text, line_number);
        }

        if(right->type == TOK_NUMBER) {
            right_value = right->number_value;
        }
        else {
            right_value = get_value(right_variable, right->text, line_number);
        }

        switch (operator_token->type) {
            case TOK_PLUS : target->value.real = left_value + right_value; break;
            case TOK_MINUS : target->value.real = left_value - right_value; break;
            case TOK_STAR : target->value.real = left_value * right_value; break;
            case TOK_SLASH : {
                if(right_value == 0.0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                target->value.real = left_value / right_value;
                break;
            }
            case TOK_MODULO : error_ez(E_TYPE_REAL_MODULO, line_number, "\0", "\0", '\0'); exit(1);
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, operator_token->text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }

    if(target != NULL && target->type == TOK_SYMBOL) {
        int left_value = 0, right_value = 0;

        if(left->type == TOK_CHAR) {
            left_value = (unsigned char)left->text[0];
        }
        else {
            left_value = (unsigned char)get_char_value(left_variable, left, line_number);
        }

        if(right->type == TOK_CHAR) {
            right_value = (unsigned char)right->text[0];
        }
        else {
            right_value = (unsigned char)get_char_value(right_variable, right, line_number);
        }

        unsigned char result;

        switch(operator_token->type) {
            case TOK_PLUS : result = (unsigned char)(left_value + right_value); break;
            case TOK_MINUS : result = (unsigned char)(left_value - right_value); break;
            case TOK_STAR : result = (unsigned char)(left_value * right_value); break;
            case TOK_SLASH : {
                if(right_value == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                result = (unsigned char)(left_value / right_value);
                break;
            }
            case TOK_MODULO : {
                if(right_value == 0) {
                    error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                    exit(1);
                }

                result = (unsigned char)(left_value % right_value);
                break;
            }
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, operator_token->text, "\0", '\0');
                exit(1);
            }
        }

        target->value.symbol = (char)result;

        return;
    }

    const char *left_text = NULL;
    const char *right_text = NULL;

    if(left->type == TOK_STRING) {
        left_text = left->text;
    }
    else {
        left_text = get_string_value(left_variable, left, line_number);
    }

    if(right->type == TOK_STRING) {
        right_text = right->text;
    }
    else {
        right_text = get_string_value(right_variable, right, line_number);
    }

    if(strlen(left_text) + strlen(right_text) + 1 > sizeof(target->value.string)) {
        error_ez(E_RUNTIME_STRING_OVERFLOW, line_number, "\0", "\0", '\0');
        exit(1);
    }

    if(target != NULL && target->type == TOK_STRING_TYPE) {

        switch(operator_token->type) {
            case TOK_PLUS : {
                char joined[sizeof(target->value.string)];

                strcpy(joined, left_text);
                strcat(joined, right_text);
                strcpy(target->value.string, joined);
                return;
            }
            case TOK_MINUS : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_STAR : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_SLASH : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            case TOK_MODULO : error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0'); exit(1);
            default : {
                error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, operator_token->text, "\0", '\0');
                exit(1);
            }
        }

        return;
    }
}

void assign_variable_comparison(const Token *variable_token, const Token *left, const Token *operator_token, const Token *right, SymbolTable *table, int line_number) {

    double left_number = 0.0, right_number = 0.0;
    const char *left_text = NULL, *right_text = NULL;

    get_variable_value(left, right, &left_number, &right_number, &left_text, &right_text, table, line_number);

    Variable *target = find_token_variable(table, variable_token);

    if(target != NULL && target->type == TOK_BOOL) {

        if(left_text && right_text) {
            int text_order = strcmp(left_text, right_text);

            switch(operator_token->type) {
                case TOK_EQUAL_EQUAL : target->value.boolean = (text_order == 0); return;
                case TOK_NOT_EQUAL : target->value.boolean = (text_order != 0); return;
                case TOK_GREATER : target->value.boolean = (text_order > 0);  return;
                case TOK_LESS : target->value.boolean = (text_order < 0);  return;
                case TOK_GREATER_EQUAL : target->value.boolean = (text_order >= 0); return;
                case TOK_LESS_EQUAL : target->value.boolean = (text_order <= 0); return;
                default: error_ez(E_COMPARE_INVALID_OPERATION, line_number,operator_token->text, "\0", '\0'); exit(1);
            }
        }

        if(left->type == TOK_NUMBER || left->type == TOK_CHAR || left->type == TOK_IDENTIFIER) {

            switch(operator_token->type) {
                case TOK_EQUAL_EQUAL : target->value.boolean = (left_number == right_number); return;
                case TOK_NOT_EQUAL : target->value.boolean = (left_number != right_number); return;
                case TOK_GREATER : target->value.boolean = (left_number > right_number); return;
                case TOK_LESS : target->value.boolean = (left_number < right_number); return;
                case TOK_GREATER_EQUAL : target->value.boolean = (left_number >= right_number); return;
                case TOK_LESS_EQUAL : target->value.boolean = (left_number <= right_number); return;
                default : error_ez(E_COMPARE_INVALID_OPERATION, line_number, operator_token->text, "\0", '\0'); exit(1);
            }
        }
    }

    error_ez(E_COMPARE_NON_BOOL_ASSIGN, line_number, "\0", "\0", '\0');
    exit(1);
}

void assign_logical_exp(const Token *variable_token, const Token *left, const Token *operator_token, const Token *right, SymbolTable *table, int line_number) {

    double left_number = 0.0, right_number = 0.0;
    const char *left_text = NULL, *right_text = NULL;

    get_variable_value(left, right, &left_number, &right_number, &left_text, &right_text, table, line_number);

    Variable *target = find_token_variable(table, variable_token);

    if(target != NULL && target->type == TOK_BOOL) {

        if(left->type == TOK_NUMBER || left->type == TOK_CHAR || left->type == TOK_IDENTIFIER) {

            switch(operator_token->type) {
                case TOK_AND : target->value.boolean = (left_number && right_number); return;
                case TOK_OR : target->value.boolean = (left_number || right_number); return;
                default : error_ez(E_LOGICAL_INVALID_OPERATOR, line_number, operator_token->text, NULL, '\0'); exit(1);
            }
        }
        else {
            error_ez(E_LOGICAL_INVALID_OPERAND, line_number, NULL, NULL, '\0');
            exit(1);
        }
    }

    error_ez(E_LOGICAL_BOOL_NOT_DECLARED, line_number, variable_token->text, NULL, '\0');
    exit(1);
}

void assign_not(const Token *variable_token, const Token *operand, SymbolTable *table, int line_number) {

    double operand_number = 0.0, unused_number = 0.0;
    const char *operand_text = NULL, *unused_text = NULL;
    Token no_second_operand = {0};
    int target_found = 0;

    get_variable_value(operand, &no_second_operand, &operand_number, &unused_number, &operand_text, &unused_text, table, line_number);

    Variable *target = find_token_variable(table, variable_token);

    if(target != NULL && target->type == TOK_BOOL) {

        target_found = 1;

        Variable *source = find_token_variable(table, operand);

        if(source != NULL && source->type == TOK_STRING_TYPE) {
            target->value.boolean = !(strlen(source->value.string) > 0);
            return;
        }

        if(operand->type == TOK_STRING) {
            target->value.boolean = !(strlen(operand->text) > 0);
            return;
        }

        if(operand->type == TOK_NUMBER || operand->type == TOK_CHAR || operand->type == TOK_IDENTIFIER) {
            target->value.boolean = !(operand_number != 0);
            return;
        }

        error_ez(E_TYPE_ASSIGN_BOOL, line_number, operand->text, variable_token->text, '\0');
        exit(1);

    }

    if(!target_found) {
        error_ez(E_NAME_NOT_DEFINED, line_number, variable_token->text, NULL, '\0');
        exit(1);
    }
}

void assign_negate(const Token *variable_token, const Token *operand, SymbolTable *table, int line_number) {

    Variable *target = find_token_variable(table, variable_token);

    if(target == NULL) {
        error_ez(E_NAME_NOT_DEFINED, line_number, variable_token->text, "\0", '\0');
        exit(1);
    }

    Variable *operand_variable = find_token_variable(table, operand);

    double value = get_value(operand_variable, operand->text, line_number);     // value of the variable after '-'

    if(target->type == TOK_WHOLE) {
        target->value.whole = -(int)value;
        return;
    }

    if(target->type == TOK_REAL) {
        target->value.real = -value;
        return;
    }

    if(target->type == TOK_SYMBOL) {
        error_ez(E_TYPE_ASSIGN_SYMBOL, line_number, operand->text, variable_token->text, '\0');
        exit(1);
    }

    if(target->type == TOK_STRING_TYPE) {
        error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0');
        exit(1);
    }

    if(target->type == TOK_BOOL) {
        error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
        exit(1);
    }
}

void get_variable_value(const Token *left, const Token *right, double *out_left_number, double *out_right_number, const char **out_left_text, const char **out_right_text, SymbolTable *table, int line_number) {
    TokenType left_type = left->type;
    TokenType right_type = right->type;

    if(left_type == TOK_NUMBER) {
        *out_left_number = left->number_value;
        *out_left_text = NULL;
    }

    if(left_type == TOK_CHAR) {
        *out_left_number = (double)left->text[0];
        *out_left_text = NULL;
    }

    if(left_type == TOK_STRING) {
        *out_left_text = left->text;
    }

    if(left_type == TOK_IDENTIFIER) {

        Variable *variable = find_token_variable(table, left);

        if(variable != NULL) {
            switch(variable->type) {
                case TOK_WHOLE : *out_left_number = variable->value.whole; *out_left_text = NULL; break;
                case TOK_REAL : *out_left_number = variable->value.real; *out_left_text = NULL; break;
                case TOK_SYMBOL : *out_left_number = variable->value.symbol; *out_left_text = NULL; break;
                case TOK_STRING_TYPE : *out_left_text = variable->value.string; break;
                case TOK_BOOL : *out_left_number = variable->value.boolean; *out_left_text = NULL; break;
                default : break;
            }
        }

        // error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, line_number, left->text, "\0", '\0');
        // exit(1);
    }

    if(right_type == TOK_NUMBER) {
        *out_right_number = right->number_value;
        *out_right_text = NULL;
    }

    if(right_type == TOK_CHAR) {
        *out_right_number = (double)right->text[0];
        *out_right_text = NULL;
    }

    if(right_type == TOK_STRING) {
        *out_right_text = right->text;
    }

    if(right_type == TOK_IDENTIFIER) {

        Variable *variable = find_token_variable(table, right);

        if(variable != NULL) {
            switch(variable->type) {
                case TOK_WHOLE : *out_right_number = variable->value.whole; *out_right_text = NULL; break;
                case TOK_REAL : *out_right_number = variable->value.real; *out_right_text = NULL; break;
                case TOK_SYMBOL : *out_right_number = variable->value.symbol; *out_right_text = NULL; break;
                case TOK_STRING_TYPE : *out_right_text = variable->value.string; break;
                case TOK_BOOL : *out_right_number = variable->value.boolean; *out_right_text = NULL; break;
                default : break;
            }
        }

        // error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, line_number, right->text, "\0", '\0');
        // exit(1);
    }
}

int is_bool_variable(char *name, SymbolTable *table) {
    Variable *variable = find_variable(table, name);

    if(variable != NULL && variable->type == TOK_BOOL) {
        return 1;
    }
    return 0;
}


void assign_expression(const Token *variable_token, const Expression *expression, SymbolTable *table, int line_number) {
    Variable *target = find_token_variable(table, variable_token);

    if(target == NULL) {
        error_ez(E_NAME_NOT_DEFINED, line_number, variable_token->text, "\0", '\0');
        exit(1);
    }

    NodeKind result_kind = node_kind(expression, expression->root, table);     // number, true/false or text: asked once, used by every check below

    if(target->type == TOK_WHOLE) {
        if(result_kind == KIND_BOOL) {        // set x = a > 5 && b: true/false can't go into a whole
            error_ez(E_TYPE_ASSIGN_WHOLE, line_number, "a true/false result", variable_token->text, '\0');
            exit(1);
        }

        if(result_kind == KIND_STRING) {      // set x = s + "!": text can only go into a string
            error_ez(E_TYPE_ASSIGN_WHOLE, line_number, "a text result", variable_token->text, '\0');
            exit(1);
        }

        target->value.whole = (int)evaluate_node(expression, expression->root, TOK_WHOLE, table, line_number);
        return;
    }

    if(target->type == TOK_REAL) {
        if(result_kind == KIND_BOOL) {
            error_ez(E_TYPE_ASSIGN_REAL, line_number, "a true/false result", variable_token->text, '\0');
            exit(1);
        }

        if(result_kind == KIND_STRING) {
            error_ez(E_TYPE_ASSIGN_REAL, line_number, "a text result", variable_token->text, '\0');
            exit(1);
        }

        target->value.real = evaluate_node(expression, expression->root, TOK_REAL, table, line_number);
        return;
    }

    if(target->type == TOK_BOOL) {
        if(result_kind == KIND_STRING) {
            error_ez(E_TYPE_ASSIGN_BOOL, line_number, "a text result", variable_token->text, '\0');
            exit(1);
        }

        if(result_kind != KIND_BOOL) {       // set b = a + 1 * 2: a number can't go into a bool
            error_ez(E_TYPE_ASSIGN_BOOL, line_number, "a number result", variable_token->text, '\0');
            exit(1);
        }

        target->value.boolean = evaluate_node(expression, expression->root, TOK_BOOL, table, line_number) != 0;
        return;
    }

    if(target->type == TOK_STRING_TYPE) {
        if(result_kind != KIND_STRING) {     // set s = a + 1: a number can't go into a string
            error_ez(E_TYPE_ASSIGN_STRING, line_number, "a math or true/false result", variable_token->text, '\0');
            exit(1);
        }

        char result_text[MAX_STRING_SIZE];      // built first, then copied: set s = s + "!" reads s while making the new text

        evaluate_string_node(expression, expression->root, table, result_text, line_number);
        strcpy(target->value.string, result_text);
        return;
    }

    if(target->type == TOK_SYMBOL) {
        if(result_kind == KIND_BOOL) {        // set c = a > 5: true/false can't go into a symbol
            error_ez(E_TYPE_ASSIGN_SYMBOL, line_number, "a true/false result", variable_token->text, '\0');
            exit(1);
        }

        if(result_kind == KIND_STRING) {      // set c = "x": a symbol takes 'x', not text
            error_ez(E_TYPE_ASSIGN_SYMBOL, line_number, "a text result", variable_token->text, '\0');
            exit(1);
        }

        // whole math on character codes: set c = c + 1 is the next letter, set c = 66 is 'B' (256 wraps back to 0)
        int code = (int)evaluate_node(expression, expression->root, TOK_WHOLE, table, line_number);
        target->value.symbol = (char)(unsigned char)code;
        return;
    }
}
