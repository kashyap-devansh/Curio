#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "interpreter.h"
#include "error.h"
#include "control_flow.h"
#include "symbol_table.h"
#include "tokenizer.h"

//---------------------------------------------- BUILDING THE TREE ---------------------------------
// adds one node to the tree and returns where it was put
int new_node(Expression *expression, NodeType type, const Token *token, int left, int right, int line_number) {
    if(expression->count >= MAX_NODES) {
        error_ez(E_PARSE_TOO_MANY_NODES, line_number, "\0", "\0", '\0');
        exit(1);
    }

    int index = expression->count;

    expression->nodes[index].type = type;
    expression->nodes[index].token = token;
    expression->nodes[index].left = left;
    expression->nodes[index].right = right;
    expression->count++;

    return index;
}

int parse_value(const TokenList *tokens, Expression *expression, int *position, int line_number) {
    const Token *token = &tokens->token[*position];

    switch(token->type) {
        case TOK_NUMBER: {
            (*position)++;
            return new_node(expression, NODE_NUMBER, token, -1, -1, line_number);
        }
        case TOK_IDENTIFIER: {
            (*position)++;
            return new_node(expression, NODE_VARIABLE, token, -1, -1, line_number);
        }
        case TOK_MINUS: {
            (*position)++;
            int child = parse_value(tokens, expression, position, line_number);
            return new_node(expression, NODE_NEGATE, token, child, -1, line_number);
        }
        case TOK_STRING: {
            (*position)++;
            return new_node(expression, NODE_STRING, token, -1, -1, line_number);
        }
        case TOK_TRUE:
        case TOK_FALSE: {
            (*position)++;
            return new_node(expression, NODE_BOOL, token, -1, -1, line_number);
        }
        case TOK_NOT: {
            (*position)++;
            int child = parse_value(tokens, expression, position, line_number);
            return new_node(expression, NODE_NOT, token, child, -1, line_number);
        }
        case TOK_LPAREN: {
            (*position)++;
            int inside = parse_or(tokens, expression, position, line_number);

            if(tokens->token[*position].type != TOK_RPAREN) {
                error_ez(E_PARSE_MISSING_RPAREN, line_number, "\0", "\0", '\0');
                exit(1);
            }
            
            (*position)++;
            return inside;
        }
        default: break;
    }

    error_ez(E_PARSE_EXPECTED_VALUE, line_number, token->text, "\0", '\0');
    exit(1);
}

int parse_product(const TokenList *tokens, Expression *expression, int *position, int line_number) {
    int left = parse_value(tokens, expression, position, line_number);

    while(tokens->token[*position].type == TOK_STAR || tokens->token[*position].type == TOK_SLASH || tokens->token[*position].type == TOK_MODULO) {
        const Token *operator_token = &tokens->token[*position];
        (*position)++;

        int right = parse_value(tokens, expression, position, line_number);
        left = new_node(expression, NODE_OPERATION, operator_token, left, right, line_number);
    }

    return left;
}

int parse_sum(const TokenList *tokens, Expression *expression, int *position, int line_number) {
    int left = parse_product(tokens, expression, position, line_number);

    while(tokens->token[*position].type == TOK_PLUS || tokens->token[*position].type == TOK_MINUS) {
        const Token *operator_token = &tokens->token[*position];
        (*position)++;

        int right = parse_product(tokens, expression, position, line_number);
        left = new_node(expression, NODE_OPERATION, operator_token, left, right, line_number);
    }

    return left;
}

// < > <= >= == !=   (all the math on both sides is done first: a + 1 > b * 2)
int parse_compare(const TokenList *tokens, Expression *expression, int *position, int line_number) {
    int left = parse_sum(tokens, expression, position, line_number);

    while(tokens->token[*position].type == TOK_LESS || tokens->token[*position].type == TOK_GREATER || tokens->token[*position].type == TOK_LESS_EQUAL || tokens->token[*position].type == TOK_GREATER_EQUAL || tokens->token[*position].type == TOK_EQUAL_EQUAL || tokens->token[*position].type == TOK_NOT_EQUAL) {
        const Token *operator_token = &tokens->token[*position];
        (*position)++;

        int right = parse_sum(tokens, expression, position, line_number);
        left = new_node(expression, NODE_OPERATION, operator_token, left, right, line_number);
    }

    return left;
}

// the word not, between && and the comparisons (like Python): not a == b is not (a == b), and not a and b is (not a) and b
// ! stays in parse_value and binds tighter than everything: !a == b is (!a) == b
int parse_not(const TokenList *tokens, Expression *expression, int *position, int line_number) {
    const Token *token = &tokens->token[*position];

    if(token->type == TOK_NOT_WORD) {
        (*position)++;
        int child = parse_not(tokens, expression, position, line_number);      // not not a
        return new_node(expression, NODE_NOT, token, child, -1, line_number);
    }

    return parse_compare(tokens, expression, position, line_number);
}

// && or and
int parse_and(const TokenList *tokens, Expression *expression, int *position, int line_number) {
    int left = parse_not(tokens, expression, position, line_number);

    while(tokens->token[*position].type == TOK_AND) {
        const Token *operator_token = &tokens->token[*position];
        (*position)++;

        int right = parse_not(tokens, expression, position, line_number);
        left = new_node(expression, NODE_OPERATION, operator_token, left, right, line_number);
    }

    return left;
}

// || or or   (lowest priority: a && b || c is (a && b) || c)
int parse_or(const TokenList *tokens, Expression *expression, int *position, int line_number) {
    int left = parse_and(tokens, expression, position, line_number);

    while(tokens->token[*position].type == TOK_OR) {
        const Token *operator_token = &tokens->token[*position];
        (*position)++;

        int right = parse_and(tokens, expression, position, line_number);
        left = new_node(expression, NODE_OPERATION, operator_token, left, right, line_number);
    }

    return left;
}

void parse_expression(const TokenList *tokens, Expression *expression, int start, TokenType end_type, int line_number) {
    int position = start;

    expression->count = 0;
    expression->root = parse_or(tokens, expression, &position, line_number);

    if(tokens->token[position].type != end_type) {
        error_ez(E_PARSE_UNEXPECTED_TOKEN, line_number, tokens->token[position].text, "\0", '\0');
        exit(1);
    }
}

// 1 if the node gives true/false, 0 if it gives a number
int is_bool_node(const Expression *expression, int index, SymbolTable *table) {
    const ExpressionNode *node = &expression->nodes[index];

    switch(node->type) {
        case NODE_BOOL: return 1;
        case NODE_NOT: return 1;
        case NODE_VARIABLE: {
            Variable *variable = find_token_variable(table, node->token);

            if(variable != NULL && variable->type == TOK_BOOL) return 1;
            return 0;
        }
        case NODE_OPERATION: {
            switch(node->token->type) {
                case TOK_LESS: return 1;
                case TOK_GREATER: return 1;
                case TOK_LESS_EQUAL: return 1;
                case TOK_GREATER_EQUAL: return 1;
                case TOK_EQUAL_EQUAL: return 1;
                case TOK_NOT_EQUAL: return 1;
                case TOK_AND: return 1;
                case TOK_OR: return 1;
                default: return 0;
            }
        }
        default: return 0;
    }
}

// 1 if the node gives text, 0 if it gives a number or true/false
int is_string_node(const Expression *expression, int index, SymbolTable *table) {
    const ExpressionNode *node = &expression->nodes[index];

    switch(node->type) {
        case NODE_STRING: return 1;
        case NODE_VARIABLE: {
            Variable *variable = find_token_variable(table, node->token);

            if(variable != NULL && variable->type == TOK_STRING_TYPE) return 1;
            return 0;
        }
        case NODE_OPERATION: {
            if(node->token->type != TOK_PLUS) return 0;     // only + works on strings: "a" + "b"

            if(is_string_node(expression, node->left, table) || is_string_node(expression, node->right, table)) return 1;
            return 0;
        }
        default: return 0;
    }
}

// writes the text of a string node into out_text, which has room for MAX_STRING_SIZE characters
void evaluate_string_node(const Expression *expression, int index, SymbolTable *table, char *out_text, int line_number) {
    const ExpressionNode *node = &expression->nodes[index];

    switch(node->type) {
        case NODE_STRING: {
            strcpy(out_text, node->token->text);
            return;
        }
        case NODE_VARIABLE: {
            Variable *variable = find_token_variable(table, node->token);

            if(variable == NULL) {
                error_ez(E_NAME_NOT_DEFINED, line_number, node->token->text, "\0", '\0');
                exit(1);
            }

            if(variable->type != TOK_STRING_TYPE) {     // "a" + 5: only text can be joined to text
                error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0');
                exit(1);
            }

            strcpy(out_text, variable->value.string);
            return;
        }
        case NODE_OPERATION: {
            if(node->token->type != TOK_PLUS) {         // "a" - "b"
                error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0');
                exit(1);
            }

            char left_text[MAX_STRING_SIZE];
            char right_text[MAX_STRING_SIZE];

            evaluate_string_node(expression, node->left, table, left_text, line_number);
            evaluate_string_node(expression, node->right, table, right_text, line_number);

            if(strlen(left_text) + strlen(right_text) >= MAX_STRING_SIZE) {
                error_ez(E_RUNTIME_STRING_OVERFLOW, line_number, "\0", "\0", '\0');
                exit(1);
            }

            strcpy(out_text, left_text);
            strcat(out_text, right_text);
            return;
        }
        default: break;
    }

    error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0');     // -"a", !"a", true as text
    exit(1);
}

// returns the value of one node and everything under it (true is 1, false is 0)
double evaluate_node(const Expression *expression, int index, TokenType target_type, SymbolTable *table, int line_number) {
    const ExpressionNode *node = &expression->nodes[index];

    switch(node->type) {
        case NODE_NUMBER: {
            if(target_type == TOK_WHOLE) return (int)node->token->number_value;
            return node->token->number_value;
        }
        case NODE_VARIABLE: {
            Variable *variable = find_token_variable(table, node->token);

            if(variable != NULL && variable->type == TOK_BOOL) return variable->value.boolean;     // only allowed in comparisons and && || ! (checked at the operator)

            if(variable != NULL && variable->type == TOK_STRING_TYPE) {      // text where a number is needed: s * 2
                error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0');
                exit(1);
            }
            return get_value(variable, node->token->text, line_number);
        }
        case NODE_NEGATE: {
            if(is_bool_node(expression, node->left, table)) {      // -true is not allowed
                error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
                exit(1);
            }

            return -evaluate_node(expression, node->left, target_type, table, line_number);
        }
        case NODE_STRING: {         // "a" * 2, -"a", !"a"
            error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0');
            exit(1);
        }
        case NODE_BOOL: {
            if(node->token->type == TOK_TRUE) return 1;
            return 0;
        }
        case NODE_NOT: {
            if(evaluate_node(expression, node->left, target_type, table, line_number) == 0) return 1;
            return 0;
        }
        case NODE_OPERATION: {
            TokenType operator_type = node->token->type;
            int left_is_string = is_string_node(expression, node->left, table);
            int right_is_string = is_string_node(expression, node->right, table);

            if((operator_type == TOK_AND || operator_type == TOK_OR) && (left_is_string || right_is_string)) {     // "a" && b
                error_ez(E_LOGICAL_INVALID_OPERAND, line_number, NULL, NULL, '\0');
                exit(1);
            }

            // comparing text: both sides must be text, then they are compared like the short form: if name == "dev" then
            if(operator_type == TOK_LESS || operator_type == TOK_GREATER || operator_type == TOK_LESS_EQUAL || operator_type == TOK_GREATER_EQUAL || operator_type == TOK_EQUAL_EQUAL || operator_type == TOK_NOT_EQUAL) {
                if(left_is_string || right_is_string) {
                    if(!left_is_string || !right_is_string) {       // "a" == 5
                        error_ez(E_COMPARE_INVALID_OPERANDS, line_number, NULL, NULL, '\0');
                        exit(1);
                    }

                    char left_text[MAX_STRING_SIZE];
                    char right_text[MAX_STRING_SIZE];

                    evaluate_string_node(expression, node->left, table, left_text, line_number);
                    evaluate_string_node(expression, node->right, table, right_text, line_number);

                    return evalute_comparison_srting(left_text, right_text, operator_type, &line_number);
                }
            }

            // && and || stop early: the right side is not calculated when the left side already decides (a != 0 && 10 / a > 1)
            if(operator_type == TOK_AND) {
                if(evaluate_node(expression, node->left, target_type, table, line_number) == 0) return 0;
                if(evaluate_node(expression, node->right, target_type, table, line_number) == 0) return 0;
                return 1;
            }

            if(operator_type == TOK_OR) {
                if(evaluate_node(expression, node->left, target_type, table, line_number) != 0) return 1;
                if(evaluate_node(expression, node->right, target_type, table, line_number) != 0) return 1;
                return 0;
            }

            // math is not allowed on true/false, like the old set: true + 1
            if(operator_type == TOK_PLUS || operator_type == TOK_MINUS || operator_type == TOK_STAR || operator_type == TOK_SLASH || operator_type == TOK_MODULO) {
                if(is_bool_node(expression, node->left, table) || is_bool_node(expression, node->right, table)) {
                    error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
                    exit(1);
                }
            }

            double left_value = evaluate_node(expression, node->left, target_type, table, line_number);
            double right_value = evaluate_node(expression, node->right, target_type, table, line_number);

            switch(operator_type) {
                case TOK_LESS: return left_value < right_value;
                case TOK_GREATER: return left_value > right_value;
                case TOK_LESS_EQUAL: return left_value <= right_value;
                case TOK_GREATER_EQUAL: return left_value >= right_value;
                case TOK_EQUAL_EQUAL: return left_value == right_value;
                case TOK_NOT_EQUAL: return left_value != right_value;
                case TOK_PLUS: return left_value + right_value;
                case TOK_MINUS: return left_value - right_value;
                case TOK_STAR: return left_value * right_value;
                case TOK_SLASH: {
                    if(right_value == 0) {
                        error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                        exit(1);
                    }

                    if(target_type == TOK_WHOLE) return (int)left_value / (int)right_value;
                    return left_value / right_value;
                }
                case TOK_MODULO: {
                    // % needs whole numbers: always on a real target, and on a bool target (a % 2 == 0) only if the values are whole
                    if(target_type == TOK_REAL || (int)left_value != left_value || (int)right_value != right_value) {
                        error_ez(E_TYPE_REAL_MODULO, line_number, "\0", "\0", '\0');
                        exit(1);
                    }

                    if((int)right_value == 0) {
                        error_ez(E_RUNTIME_DIV_BY_ZERO, line_number, "\0", "\0", '\0');
                        exit(1);
                    }

                    return (int)left_value % (int)right_value;
                }
                default: break;
            }

            error_ez(E_RUNTIME_UNKNOWN_OPERATOR, line_number, node->token->text, "\0", '\0');
            exit(1);
        }
    }

    return 0;
}
