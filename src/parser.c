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
    expression->nodes[index].kind = KIND_NOT_CHECKED;
    expression->nodes[index].checked = 0;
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
        case TOK_CHAR: {
            (*position)++;
            return new_node(expression, NODE_SYMBOL, token, -1, -1, line_number);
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

// && or and
int parse_and(const TokenList *tokens, Expression *expression, int *position, int line_number) {
    int left = parse_compare(tokens, expression, position, line_number);

    while(tokens->token[*position].type == TOK_AND) {
        const Token *operator_token = &tokens->token[*position];
        (*position)++;

        int right = parse_compare(tokens, expression, position, line_number);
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
// works out what a node gives the first time, then remembers it: set i = i + 1 in a loop doesn't check i's type every time
// the tree is only read everywhere else (const), but its nodes were made with malloc, so writing the remembered kind is safe
NodeKind node_kind(const Expression *expression, int index, SymbolTable *table) {
    ExpressionNode *node = (ExpressionNode *)&expression->nodes[index];

    if(node->kind != KIND_NOT_CHECKED) return node->kind;

    switch(node->type) {
        case NODE_BOOL: node->kind = KIND_BOOL; return node->kind;
        case NODE_NOT: node->kind = KIND_BOOL; return node->kind;
        case NODE_STRING: node->kind = KIND_STRING; return node->kind;
        case NODE_VARIABLE: {
            Variable *variable = find_token_variable(table, node->token);

            if(variable == NULL) return KIND_NUMBER;        // not made yet: not remembered, the value lookup gives the error

            if(variable->type == TOK_BOOL) node->kind = KIND_BOOL;
            else if(variable->type == TOK_STRING_TYPE) node->kind = KIND_STRING;
            else node->kind = KIND_NUMBER;
            return node->kind;
        }
        case NODE_OPERATION: {
            switch(node->token->type) {
                case TOK_LESS: node->kind = KIND_BOOL; return node->kind;
                case TOK_GREATER: node->kind = KIND_BOOL; return node->kind;
                case TOK_LESS_EQUAL: node->kind = KIND_BOOL; return node->kind;
                case TOK_GREATER_EQUAL: node->kind = KIND_BOOL; return node->kind;
                case TOK_EQUAL_EQUAL: node->kind = KIND_BOOL; return node->kind;
                case TOK_NOT_EQUAL: node->kind = KIND_BOOL; return node->kind;
                case TOK_AND: node->kind = KIND_BOOL; return node->kind;
                case TOK_OR: node->kind = KIND_BOOL; return node->kind;
                default: break;
            }

            if(node->token->type != TOK_PLUS) {         // only + works on strings: "a" + "b"
                node->kind = KIND_NUMBER;
                return node->kind;
            }

            NodeKind left_kind = node_kind(expression, node->left, table);
            NodeKind right_kind = node_kind(expression, node->right, table);
            NodeKind kind = KIND_NUMBER;

            if(left_kind == KIND_STRING || right_kind == KIND_STRING) kind = KIND_STRING;

            // remembered only when both sides are known: a side with a variable that isn't made yet is checked again next time
            if(expression->nodes[node->left].kind != KIND_NOT_CHECKED && expression->nodes[node->right].kind != KIND_NOT_CHECKED) node->kind = kind;
            return kind;
        }
        default: node->kind = KIND_NUMBER; return node->kind;      // a number, a symbol, -value
    }
}

int is_bool_node(const Expression *expression, int index, SymbolTable *table) {
    if(node_kind(expression, index, table) == KIND_BOOL) return 1;
    return 0;
}

// 1 if the node gives text, 0 if it gives a number or true/false
int is_string_node(const Expression *expression, int index, SymbolTable *table) {
    if(node_kind(expression, index, table) == KIND_STRING) return 1;
    return 0;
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

// compares the text of both sides of a comparison: name == "dev"
// its own function, so the two text buffers are only made when text is compared, not on every call of evaluate_node
int compare_string_nodes(const Expression *expression, const ExpressionNode *node, SymbolTable *table, int line_number) {
    char left_text[MAX_STRING_SIZE];
    char right_text[MAX_STRING_SIZE];

    evaluate_string_node(expression, node->left, table, left_text, line_number);
    evaluate_string_node(expression, node->right, table, right_text, line_number);

    return evalute_comparison_srting(left_text, right_text, node->token->type, &line_number);
}

// the value of one side of an operator: a number or a whole/real variable is read right here (set i = i + 1),
// anything else (a + b) * 2 goes back to evaluate_node. Most sides are a plain number or name, so this saves a call each time
double get_side_value(const Expression *expression, int index, TokenType target_type, SymbolTable *table, int line_number) {
    const ExpressionNode *node = &expression->nodes[index];

    if(node->type == NODE_NUMBER) return node->token->number_value;

    if(node->type == NODE_VARIABLE && node->token->variable != NULL) {      // remembered by find_token_variable the first time
        if(node->token->variable->type == TOK_WHOLE) return node->token->variable->value.whole;
        if(node->token->variable->type == TOK_REAL) return node->token->variable->value.real;
    }

    return evaluate_node(expression, index, target_type, table, line_number);
}

// returns the value of one node and everything under it (true is 1, false is 0)
double evaluate_node(const Expression *expression, int index, TokenType target_type, SymbolTable *table, int line_number) {
    const ExpressionNode *node = &expression->nodes[index];

    switch(node->type) {
        case NODE_NUMBER: return node->token->number_value;        // 2.5 stays 2.5 even for a whole target: set a = a * 2.5 is 17.5, cut to 17 at the end
        case NODE_VARIABLE: {
            Variable *variable = find_token_variable(table, node->token);

            if(variable == NULL) {
                error_ez(E_NAME_NOT_FOUND_VALUE, line_number, node->token->text, "\0", '\0');
                exit(1);
            }

            switch(variable->type) {
                case TOK_WHOLE: return variable->value.whole;
                case TOK_REAL: return variable->value.real;
                case TOK_BOOL: return variable->value.boolean;      // only allowed in comparisons and && || ! (checked at the operator)
                case TOK_SYMBOL: return (unsigned char)variable->value.symbol;      // a symbol is its character code: 'a' is 97
                default: break;
            }

            error_ez(E_TYPE_INVALID_STRING_OPERATION, line_number, "\0", "\0", '\0');        // text where a number is needed: s * 2
            exit(1);
        }
        case NODE_NEGATE: {
            if(is_bool_node(expression, node->left, table)) {      // -true is not allowed
                error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
                exit(1);
            }

            return -evaluate_node(expression, node->left, target_type, table, line_number);
        }
        case NODE_SYMBOL: return (unsigned char)node->token->text[0];      // 'a' is 97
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
            // the checks below can only fail the first time: a variable's type can't change after make, so once an operator
            // on two numbers has passed them, it is marked checked and goes straight to the math (set i = i + 1 in a loop)
            if(!node->checked) {
                NodeKind left_kind = node_kind(expression, node->left, table);         // asked once for each side, then used by every check below
                NodeKind right_kind = node_kind(expression, node->right, table);
                int left_is_string = left_kind == KIND_STRING;
                int right_is_string = right_kind == KIND_STRING;

                if((operator_type == TOK_AND || operator_type == TOK_OR) && (left_is_string || right_is_string)) {     // "a" && b
                    error_ez(E_LOGICAL_INVALID_OPERAND, line_number, NULL, NULL, '\0');
                    exit(1);
                }

                // comparing text: both sides must be text, then they are compared letter by letter: if name == "dev" then
                if(operator_type == TOK_LESS || operator_type == TOK_GREATER || operator_type == TOK_LESS_EQUAL || operator_type == TOK_GREATER_EQUAL || operator_type == TOK_EQUAL_EQUAL || operator_type == TOK_NOT_EQUAL) {
                    if(left_is_string || right_is_string) {
                        if(!left_is_string || !right_is_string) {       // "a" == 5
                            error_ez(E_COMPARE_INVALID_OPERANDS, line_number, NULL, NULL, '\0');
                            exit(1);
                        }

                        return compare_string_nodes(expression, node, table, line_number);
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
                    if(left_kind == KIND_BOOL || right_kind == KIND_BOOL) {
                        error_ez(E_TYPE_INVALID_BOOL_OPERATION, line_number, "\0", "\0", '\0');
                        exit(1);
                    }
                }

                // two numbers: remembered, so next time this operator skips every check above
                if(left_kind == KIND_NUMBER && right_kind == KIND_NUMBER && expression->nodes[node->left].kind != KIND_NOT_CHECKED && expression->nodes[node->right].kind != KIND_NOT_CHECKED) {
                    ExpressionNode *changeable_node = (ExpressionNode *)node;       // the tree is only read everywhere else, like node_kind
                    changeable_node->checked = 1;
                }
            }

            double left_value = get_side_value(expression, node->left, target_type, table, line_number);
            double right_value = get_side_value(expression, node->right, target_type, table, line_number);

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

                    // whole division only when both values are whole: set a = 7 / 2 is 3, but set a = 7 / 2.5 is 2.8, cut to 2 at the end
                    if(target_type == TOK_WHOLE && (int)left_value == left_value && (int)right_value == right_value) return (int)left_value / (int)right_value;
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
