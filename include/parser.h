#ifndef PARSER_H
#define PARSER_H

#include "tokenizer.h"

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

#endif

