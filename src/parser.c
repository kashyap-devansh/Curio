#include <stdio.h>
#include <stdlib.h>

#include "parser.h"
#include "interpreter.h"
#include "error.h"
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
        case TOK_LPAREN: {
            (*position)++;
            int inside = parse_sum(tokens, expression, position, line_number);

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

void parse_expression(const TokenList *tokens, Expression *expression, int line_number) {
    int position = 3;

    expression->count = 0;
    expression->root = parse_sum(tokens, expression, &position, line_number);

    if(tokens->token[position].type != TOK_END) {
        error_ez(E_PARSE_UNEXPECTED_TOKEN, line_number, tokens->token[position].text, "\0", '\0');
        exit(1);
    }
}

// returns the value of one node and everything under it
double evaluate_node(const Expression *expression, int index, TokenType target_type, SymbolTable *table, int line_number) {
    const ExpressionNode *node = &expression->nodes[index];

    switch(node->type) {
        case NODE_NUMBER: {
            if(target_type == TOK_WHOLE) return (int)node->token->number_value;
            return node->token->number_value;
        }
        case NODE_VARIABLE: {
            Variable *variable = find_token_variable(table, node->token);
            return get_value(variable, node->token->text, line_number);
        }
        case NODE_NEGATE: {
            return -evaluate_node(expression, node->left, target_type, table, line_number);
        }
        case NODE_OPERATION: {
            double left_value = evaluate_node(expression, node->left, target_type, table, line_number);
            double right_value = evaluate_node(expression, node->right, target_type, table, line_number);

            switch(node->token->type) {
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
                    if(target_type != TOK_WHOLE) {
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
