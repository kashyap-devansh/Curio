#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "control_flow.h"
#include "interpreter.h"
#include "symbol_table.h"
#include "tokenizer.h"
#include "error.h"
#include "parser.h"

// Gives the next line (already tokenized) and moves the position forward by one
static const TokenList *read_next_line(Context *ctx) {
    return &ctx->program->lines[ctx->next_line++].tokens;
}

//------------------------------------------ JUMPS ------------------------------------------

// moves to the line at 'line_index': it runs next. Every if, else, while and repeat knows where its block ends (tokens->jump),
// found once by find_jumps when the program was loaded, so it jumps there instead of searching line by line
void jump_to_line(Context *ctx, int line_index) {
    ctx->next_line = line_index;
    ctx->line_number = line_index;      // line_number is the number of the line just run: the next one is line_index + 1
}

// Rounds a repeat count down to a whole number: 2.9 -> 2, -0.5 -> -1 (a count of 0 or less runs the block 0 times)
int floor_repeat_count(double count) {
    int whole_count = (int)count;       // (int) cuts toward 0: 2.9 -> 2, but -0.5 -> 0

    if(count < whole_count) {
        whole_count--;                  // below 0 the cut went up, so go one down: -0.5 -> -1
    }

    return whole_count;
}

//------------------------------------------ VALUES AND EVALUATION FUNCTIONS ------------------------------------------

int evalute_comparison_srting(const char *left_text, const char *right_text, TokenType operator_type, int *line_number) {
    switch(operator_type) {
        case TOK_EQUAL_EQUAL : return (strcmp(left_text, right_text) == 0);
        case TOK_NOT_EQUAL : return (strcmp(left_text, right_text) != 0);
        case TOK_GREATER : return (strcmp(left_text, right_text) > 0);
        case TOK_LESS : return (strcmp(left_text, right_text) < 0);
        case TOK_GREATER_EQUAL : return (strcmp(left_text, right_text) >= 0);
        case TOK_LESS_EQUAL : return (strcmp(left_text, right_text) <= 0);
        default : error_ez(E_COMPARE_INVALID_OPERATION, *line_number, "\0", "\0", '\0'); exit(1);
    }

    return 0;
}

// if <expression> then: any condition, built into a tree by the parser when the program was loaded
void handle_expression_if(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    if(!is_bool_node(tokens->expression, tokens->expression->root, table)) {      // if a + 1 then: the condition must be true/false
        error_ez(E_SYNTAX_IF_BOOL_INVALID, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    int condition = evaluate_node(tokens->expression, tokens->expression->root, TOK_BOOL, table, ctx->line_number) != 0;

    if(tokens->token[tokens->count - 2].type != TOK_THEN) {      // nothing may come after 'then'
        error_ez(E_SYNTAX_IF_MISSING_THEN, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(!condition) {
        if(tokens->jump == -1) {        // no else and no endif after this if
            error_ez(E_SYNTAX_IF_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1);
        }

        jump_to_line(ctx, tokens->jump + 1);    // the line after its else (the else part runs) or after its endif
    }
}

// while <expression> do: any condition, built into a tree by the parser when the program was loaded
void handle_expression_while(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;
    int loop_end = tokens->jump;        // the endwhile of this while, found when the program was loaded

    if(loop_end == -1) { error_ez(E_SYNTAX_WHILE_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1); }

    // checked once, before the first pass: the answers can't change while the loop runs
    if(!is_bool_node(tokens->expression, tokens->expression->root, table)) {      // while a + 1 do: the condition must be true/false
        error_ez(E_SYNTAX_WHILE_INVALID_CONDITION, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(tokens->token[tokens->count - 2].type != TOK_DO) { error_ez(E_SYNTAX_WHILE_MISSING_DO, ctx->line_number, NULL, NULL, '\0'); exit(1); }     // nothing may come after 'do'

    while(1) {
        // the condition is calculated again on every pass, because the lines inside the loop change its variables
        int condition = evaluate_node(tokens->expression, tokens->expression->root, TOK_BOOL, table, ctx->line_number) != 0;

        if(!condition) {
            jump_to_line(ctx, loop_end + 1);        // straight past endwhile
            return;
        }

        int found_break = 0;

        // runs the lines up to endwhile: an if, while or repeat inside runs its own block and comes back past its end
        while(ctx->next_line < loop_end) {
            (ctx->line_number)++;

            const TokenList *line_tokens = read_next_line(ctx);

            if(line_tokens->count == 0) continue;

            if(line_tokens->token[0].type == TOK_BREAK) {
                found_break = 1;
                break;
            }

            if(line_tokens->token[0].type == TOK_CONTINUE) break;       // back to the condition

            interpret(line_tokens, ctx, table);
        }

        if(found_break) {
            jump_to_line(ctx, loop_end + 1);
            return;
        }

        ctx->next_line = loop_start;
        ctx->line_number = loop_start_line_number;
    }
}

// repeat <expression> times: any count, built into a tree by the parser when the program was loaded
void handle_expression_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;
    int loop_end = tokens->jump;        // the endrepeat of this repeat, found when the program was loaded

    if(loop_end == -1) { error_ez(E_SYNTAX_REPEAT_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1); }

    if(is_bool_node(tokens->expression, tokens->expression->root, table)) {      // repeat a > 3 times: the count must be a number
        error_ez(E_TYPE_REPEAT_NON_NUMERIC, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(is_string_node(tokens->expression, tokens->expression->root, table)) {      // repeat "a" + "b" times
        error_ez(E_TYPE_REPEAT_NON_NUMERIC, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    // calculated once, before the loop, with normal (not whole number) math, then rounded down: repeat r * 2 times with r = 2.25 runs 4 times
    int repeat_count = floor_repeat_count(evaluate_node(tokens->expression, tokens->expression->root, TOK_BOOL, table, ctx->line_number));

    if(tokens->token[tokens->count - 2].type != TOK_TIMES) { error_ez(E_SYNTAX_REPEAT_MISSING_TIMES, ctx->line_number, NULL, NULL, '\0'); exit(1); }     // nothing may come after 'times'

    for(int iteration = 0; iteration < repeat_count; iteration++) {
        ctx->next_line = loop_start;
        ctx->line_number = loop_start_line_number;

        int found_break = 0;

        // runs the lines up to endrepeat: an if, while or repeat inside runs its own block and comes back past its end
        while(ctx->next_line < loop_end) {
            (ctx->line_number)++;

            const TokenList *line_tokens = read_next_line(ctx);

            if(line_tokens->count == 0) continue;

            if(line_tokens->token[0].type == TOK_BREAK) {
                found_break = 1;
                break;
            }

            if(line_tokens->token[0].type == TOK_CONTINUE) break;       // on to the next pass

            interpret(line_tokens, ctx, table);
        }

        if(found_break) break;
    }

    jump_to_line(ctx, loop_end + 1);        // straight past endrepeat (also when the count is 0 or less)
}
