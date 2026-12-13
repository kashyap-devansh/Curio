#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "assignment.h"
#include "symbol_table.h"
#include "tokenizer.h"
#include "error.h"
#include "interpreter.h"


// set s = s + "!": its own function, so the text buffer is only made for string targets, not on every set a = a + 1
void assign_string_expression(Variable *target, const Expression *expression, SymbolTable *table, int line_number) {
    char result_text[MAX_STRING_SIZE];      // built first, then copied: set s = s + "!" reads s while making the new text

    evaluate_string_node(expression, expression->root, table, result_text, line_number);
    strcpy(target->value.string, result_text);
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

        assign_string_expression(target, expression, table, line_number);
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
