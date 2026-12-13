#ifndef PARSER_H
#define PARSER_H

#include "tokenizer.h"
#include "symbol_table.h"

#define MAX_NODES 100

typedef enum {
    NODE_NUMBER,
    NODE_VARIABLE,
    NODE_NEGATE,
    NODE_OPERATION,
    NODE_BOOL,          // true, false
    NODE_NOT,           // !a   (one child)
    NODE_STRING,        // "text"
    NODE_SYMBOL         // 'a'   (works as its character code in math and comparisons: 'a' is 97)
} NodeType;

typedef enum {
    KIND_NOT_CHECKED,   // not worked out yet
    KIND_NUMBER,        // a + 1, 'a', -r
    KIND_BOOL,          // true, a > 5, b && c, !b
    KIND_STRING         // "hi", s + "!"
} NodeKind;

typedef struct {
    NodeType type;
    const Token *token;
    int left;
    int right;
    NodeKind kind;      // what the node gives, remembered after the first check (a variable's type can't change after make)
    int checked;        // operators only: 1 once the type checks passed with a number on both sides, so they are skipped next time
} ExpressionNode;

typedef struct Expression {
    ExpressionNode nodes[MAX_NODES];
    int count;
    int root;
} Expression;

void parse_expression(const TokenList *tokens, Expression *expression, int start, TokenType end_type, int line_number);  // builds the tree from token 'start' up to the token 'end_type' (TOK_END for set, TOK_THEN / TOK_DO / TOK_TIMES for if / while / repeat)
int parse_or(const TokenList *tokens, Expression *expression, int *position, int line_number);  // ||  (lowest priority)
int parse_and(const TokenList *tokens, Expression *expression, int *position, int line_number);  // &&
int parse_compare(const TokenList *tokens, Expression *expression, int *position, int line_number);  // < > <= >= == !=
int parse_sum(const TokenList *tokens, Expression *expression, int *position, int line_number);  // + -
int parse_product(const TokenList *tokens, Expression *expression, int *position, int line_number);  // * / %
int parse_value(const TokenList *tokens, Expression *expression, int *position, int line_number);  // number, name, -value, (...) (highest priority)
int new_node(Expression *expression, NodeType type, const Token *token, int left, int right, int line_number);  // adds one node, returns its index 
NodeKind node_kind(const Expression *expression, int index, SymbolTable *table);  // number, true/false or text: worked out once, then remembered in the node
int is_bool_node(const Expression *expression, int index, SymbolTable *table);  // 1 if the node gives true/false (a bool, a comparison, && || !), 0 if it gives a number
int is_string_node(const Expression *expression, int index, SymbolTable *table);  // 1 if the node gives text (a string, a string variable, or strings joined with +)
void evaluate_string_node(const Expression *expression, int index, SymbolTable *table, char *out_text, int line_number);  // writes the text of the node into out_text (MAX_STRING_SIZE)
int compare_string_nodes(const Expression *expression, const ExpressionNode *node, SymbolTable *table, int line_number);  // 1 or 0: compares the text of both sides (name == "dev")
double get_side_value(const Expression *expression, int index, TokenType target_type, SymbolTable *table, int line_number);  // a number or variable read directly, anything else through evaluate_node
double evaluate_node(const Expression *expression, int index, TokenType target_type, SymbolTable *table, int line_number);  // returrns the value of the node and everything under it

#endif
