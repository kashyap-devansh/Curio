#ifndef PARSER_H
#define PARSER_H

#include "tokenizer.h"
#include "symbol_table.h"

#define MAX_NODES 100

typedef enum {
    NODE_NUMBER,
    NODE_VARIABLE,
    NODE_NEGATE,
    NODE_OPERATION
} NodeType;

typedef struct {
    NodeType type;
    const Token *token;
    int left;
    int right;
} ExpressionNode;

typedef struct Expression {
    ExpressionNode nodes[MAX_NODES];
    int count;
    int root;
} Expression;

void parse_expression(const TokenList *tokens, Expression *expression, int line_number);  //builds the tree for: set <x> = <expression>
int parse_sum(const TokenList *tokens, Expression *expression, int *position, int line_number);  // + - (lowest priority)
int parse_product(const TokenList *tokens, Expression *expression, int *position, int line_number);  // * / %
int parse_value(const TokenList *tokens, Expression *expression, int *position, int line_number);  // number, name, -value, (...) (highest priority)
int new_node(Expression *expression, NodeType type, const Token *token, int left, int right, int line_number);  // adds one node, returns its index 
double evaluate_node(const Expression *expression, int index, TokenType target_type, SymbolTable *table, int line_number);  // returrns the value of the node and everything under it

#endif
