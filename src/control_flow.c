#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "control_flow.h"
#include "interpreter.h"
#include "symbol_table.h"
#include "tokenizer.h"
#include "error.h"
#include "parser.h"

// 1 while the program still has lines after the current position
static int has_next_line(const Context *ctx) {
    return ctx->next_line < ctx->program->line_count;
}

// Gives the next line (already tokenized) and moves the position forward by one
static const TokenList *read_next_line(Context *ctx) {
    return &ctx->program->lines[ctx->next_line++].tokens;
}

//------------------------------------------ IF STATEMENTS FUNCTIONS ------------------------------------------

int skip_until_else_or_endif(Context *ctx) {
    int depth = 1;

    while(has_next_line(ctx)) {
        (ctx->line_number)++;

        const TokenList *line_tokens = read_next_line(ctx);

        if(line_tokens->count == 0) continue;

        if(line_tokens->token[0].type == TOK_IF) {
            depth++;
        }

        if(line_tokens->token[0].type == TOK_END_IF) {
            depth--;
        }

        if(depth == 1 && line_tokens->token[0].type == TOK_ELSE) {
            return TOK_ELSE;
        }

        if(depth == 0) {
            return TOK_END_IF;
        }
    }

    return -1;
}

int skip_until_endif(Context *ctx) {
    int depth = 1;

    while(has_next_line(ctx)) {
        (ctx->line_number)++;

        const TokenList *line_tokens = read_next_line(ctx);
        if(line_tokens->count == 0) continue;

        if(line_tokens->token[0].type == TOK_IF) depth++;

        if(line_tokens->token[0].type == TOK_END_IF) depth--;

        if(depth == 0) return TOK_END_IF;
    }

    return -1;
}


//------------------------------------------ WHILE STATEMENTS FUNCTIONS ------------------------------------------

int skip_until_endwhile(Context *ctx) {
    int depth = 1;
    int current_line;

    while (1) {
        current_line = ctx->next_line;

        if (!has_next_line(ctx))
            return -1;

        (ctx->line_number)++;

        const TokenList *line_tokens = read_next_line(ctx);
        if (line_tokens->count == 0) continue;

        if (line_tokens->token[0].type == TOK_WHILE_LOOP)
            depth++;

        if (line_tokens->token[0].type == TOK_END_WHILE) {
            depth--;

            if (depth == 0) {
                ctx->next_line = current_line;
                (ctx->line_number)--;
                return TOK_END_WHILE;
            }
        }
    }
}


//------------------------------------------ REPEAT STATEMENTS FUNCTIONS ------------------------------------------

int skip_until_endrepeat(Context *ctx) {
    int depth = 1;

    while(has_next_line(ctx)) {
        (ctx->line_number)++;

        const TokenList *line_tokens = read_next_line(ctx);

        if(line_tokens->count == 0) continue;;

        if(line_tokens->token[0].type == TOK_REPEAT_LOOP) depth++;

        if(line_tokens->token[0].type == TOK_END_REPEAT) depth--;

        if(depth == 0) return TOK_END_REPEAT;
    }

    return -1;
}

// Rounds a repeat count down to a whole number: 2.9 -> 2, -0.5 -> -1 (a count of 0 or less runs the block 0 times)
int floor_repeat_count(double count) {
    int whole_count = (int)count;       // (int) cuts toward 0: 2.9 -> 2, but -0.5 -> 0

    if(count < whole_count) {
        whole_count--;                  // below 0 the cut went up, so go one down: -0.5 -> -1
    }

    return whole_count;
}

int control_loop(Context *ctx, TokenType loop_type) {

    while(has_next_line(ctx)) {
        (ctx->line_number)++;

        const TokenList *line_tokens = read_next_line(ctx);

        if(line_tokens->count == 0) continue;

        if(line_tokens->token[0].type == TOK_END_REPEAT && loop_type == TOK_REPEAT_LOOP) return TOK_END_REPEAT;

        if(line_tokens->token[0].type == TOK_END_WHILE && loop_type == TOK_WHILE_LOOP) return TOK_END_WHILE;
    }

    return -1;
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
        int block_end = skip_until_else_or_endif(ctx);

        if(block_end == -1) {
            error_ez(E_SYNTAX_IF_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1);
        }
        else if(block_end == TOK_ELSE) return;
    }

    return;
}

// while <expression> do: any condition, built into a tree by the parser when the program was loaded
void handle_expression_while(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;

    // checked once, before the first pass: the answers can't change while the loop runs
    if(!is_bool_node(tokens->expression, tokens->expression->root, table)) {      // while a + 1 do: the condition must be true/false
        error_ez(E_SYNTAX_WHILE_INVALID_CONDITION, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(tokens->token[tokens->count - 2].type != TOK_DO) { error_ez(E_SYNTAX_WHILE_MISSING_DO, ctx->line_number, NULL, NULL, '\0'); exit(1); }     // nothing may come after 'do'

    while(1) {
        // the condition is calculated again on every pass, because the lines inside the loop change its variables
        int condition = evaluate_node(tokens->expression, tokens->expression->root, TOK_BOOL, table, ctx->line_number) != 0;

        if(!condition) {
            if(skip_until_endwhile(ctx) == -1) {
                error_ez(E_SYNTAX_WHILE_MISSING_END, ctx->line_number, NULL, NULL, '\0');
                exit(1);
            }
            return;
        }

        int depth = 1;
        int found_end = 0;
        int found_break = 0;
        int found_continue = 0;

        while(has_next_line(ctx)) {
            (ctx->line_number)++;

            const TokenList *line_tokens = read_next_line(ctx);

            if(line_tokens->count == 0) continue;

            if(line_tokens->token[0].type == TOK_BREAK) {
                found_break = 1;
                break;
            }

            if(line_tokens->token[0].type == TOK_CONTINUE) {
                found_continue = 1;
                break;
            }

            if(line_tokens->token[0].type == TOK_WHILE_LOOP) depth++;

            if(line_tokens->token[0].type == TOK_END_WHILE) {
                depth--;

                if(depth == 0) {
                    found_end = 1;
                    break;
                }
                continue;
            }

            interpret(line_tokens, ctx, table);
        }

        if(found_break) {
            if(!found_end) {
                if(skip_until_endwhile(ctx) == -1) {
                    error_ez(E_SYNTAX_WHILE_MISSING_END, ctx->line_number, NULL, NULL, '\0');
                    exit(1);
                }
            }

            return;
        }

        if(found_continue) {
            if(!found_end) {
                if(skip_until_endwhile(ctx) == -1) {
                    error_ez(E_SYNTAX_WHILE_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1);
                }
            }

            ctx->next_line = loop_start;
            ctx->line_number = loop_start_line_number;
            continue;
        }

        if(!found_end) { error_ez(E_SYNTAX_WHILE_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1); }

        ctx->next_line = loop_start;
        ctx->line_number = loop_start_line_number;
    }
}

// repeat <expression> times: any count, built into a tree by the parser when the program was loaded
void handle_expression_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;
    int found_break = 0;
    
    if(is_bool_node(tokens->expression, tokens->expression->root, table)) {      // repeat a > 3 times: the count must be a number
        error_ez(E_TYPE_REPEAT_NON_NUMERIC, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(is_string_node(tokens->expression, tokens->expression->root, table)) {      // repeat "a" + "b" times
        error_ez(E_TYPE_REPEAT_NON_NUMERIC, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    // calculated once, before the loop, with normal (not whole number) math, then rounded down: repeat r * 2 times with r = 2.25 runs 4 times
    int repeat_count = floor_repeat_count(evaluate_node(tokens->expression, tokens->expression->root, TOK_BOOL, table, ctx->line_number));

    if(tokens->token[tokens->count - 2].type != TOK_TIMES) { error_ez(E_SYNTAX_REPEAT_MISSING_TIMES, ctx->line_number, NULL, NULL, '\0'); exit(1); }     // nothing may come after 'times'
    
    if(repeat_count <= 0) {
        int block_end = skip_until_endrepeat(ctx);

        if(block_end == -1) {
            error_ez(E_SYNTAX_REPEAT_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1);
        }
        else if(block_end == TOK_END_REPEAT) return;
    }

    for(int iteration = 0; iteration < repeat_count; iteration++) {

        ctx->next_line = loop_start;
        ctx->line_number = loop_start_line_number;

        int found_end = 0;
        int found_continue = 0;

        while(has_next_line(ctx)) {
            (ctx->line_number)++;

            const TokenList *line_tokens = read_next_line(ctx);
            if(line_tokens->count == 0) continue;

            if(line_tokens->token[0].type == TOK_BREAK) {
                found_break = 1;
                break;
            }

            if(line_tokens->token[0].type == TOK_CONTINUE) {
                found_continue = 1;
                break;
            }

            if(line_tokens->token[0].type == TOK_END_REPEAT) {
                found_end = 1;
                break;
            }

            interpret(line_tokens, ctx, table);
        }

        if(found_break) break;

        if(found_continue) {
            int block_end = control_loop(ctx, TOK_REPEAT_LOOP);

            if(block_end == -1) {
                error_ez(E_SYNTAX_REPEAT_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1);
            }
            else if(block_end == TOK_END_REPEAT)
            continue;
        }

        if(!found_end) { error_ez(E_SYNTAX_REPEAT_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1); }
    }

    if(found_break) {
        int block_end = control_loop(ctx, TOK_REPEAT_LOOP);

        if(block_end == -1) {
            error_ez(E_SYNTAX_REPEAT_MISSING_END, ctx->line_number, NULL, NULL, '\0'); exit(1);
        }
        else if(block_end == TOK_END_REPEAT) return;
    }
}
