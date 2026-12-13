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

void handle_bool_if(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int condition = 0;

    if(tokens->count == 6) {
        int left_bool = resolve_bool_value(&tokens->token[1], table, &ctx->line_number);
        int right_bool = resolve_bool_value(&tokens->token[3], table, &ctx->line_number);    

        condition = evalute_logical_op(left_bool, right_bool, &tokens->token[2], &ctx->line_number);

        if(tokens->token[4].type != TOK_THEN || tokens->token[5].type != TOK_END) {
            error_ez(E_SYNTAX_IF_MISSING_THEN, ctx->line_number, NULL, NULL, '\0');
            exit(1);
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

    if(tokens->count == 4) {
        condition = resolve_bool_value(&tokens->token[1], table, &ctx->line_number);

        if(tokens->token[2].type != TOK_THEN || tokens->token[3].type != TOK_END) {
            error_ez(E_SYNTAX_IF_MISSING_THEN, ctx->line_number, "\0", "\0", '\0');
            exit(1);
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

    error_ez(E_SYNTAX_IF_BOOL_INVALID, ctx->line_number, NULL, NULL, '\0');
    exit(1);
}

void handle_comparison_if(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    double left_number = 0, right_number = 0;
    int left_is_number = 0, right_is_number = 0;

    const char *left_text = NULL;
    const char *right_text = NULL;
    int is_string = 0;

    int condition = 0;

    resolve_value(&tokens->token[1], &left_number, &left_is_number, &left_text, &is_string, table, ctx->line_number);
    resolve_value(&tokens->token[3], &right_number, &right_is_number, &right_text, &is_string, table, ctx->line_number);

    if(is_string) {
        if(left_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[1].text, "\0", '\0'); exit(1); }

        if(right_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[3].text, "\0", '\0'); exit(1); }
    }
    else {
        if(!left_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[1].text, "\0", '\0'); exit(1); }

        if(!right_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[3].text, "\0", '\0'); exit(1); }
    }

    if((left_text != NULL && right_number) || (right_text != NULL && left_number)) {
        error_ez(E_COMPARE_INVALID_OPERANDS, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(is_string) condition = evalute_comparison_srting(left_text, right_text, tokens->token[2].type, &ctx->line_number);
    else condition = evaluate_comparison_numeric(left_number, right_number, tokens->token[2].type, &ctx->line_number);

    if(tokens->token[4].type != TOK_THEN || tokens->token[5].type != TOK_END) {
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

void handle_logical_if(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    double left_first_number = 0, left_second_number = 0;
    int left_first_is_number = 0, left_second_is_number = 0;

    double right_first_number = 0, right_second_number = 0;
    int right_first_is_number = 0, right_second_is_number = 0;

    const char *left_first_text = NULL;
    const char *left_second_text = NULL;
    int is_left_string = 0;

    const char *right_first_text = NULL;
    const char *right_second_text = NULL;
    int is_right_string = 0;

    int left_result = 0, right_result = 0;

    resolve_value(&tokens->token[1], &left_first_number, &left_first_is_number, &left_first_text, &is_left_string, table, ctx->line_number);
    resolve_value(&tokens->token[3], &left_second_number, &left_second_is_number, &left_second_text, &is_left_string, table, ctx->line_number);

    if(is_left_string) {
        if(left_first_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[1].text, NULL, '\0'); exit(1); }

        if(left_second_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[3].text, NULL, '\0'); exit(1); }
    }
    else {
        if(!left_first_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[1].text, NULL, '\0'); exit(1); }

        if(!left_second_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[3].text, NULL, '\0'); exit(1); }
    }

    if((left_first_text != NULL && left_second_is_number) || (left_second_text != NULL && left_first_is_number)) {
        error_ez(E_COMPARE_INVALID_OPERANDS, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(is_left_string) left_result = evalute_comparison_srting(left_first_text, left_second_text, tokens->token[2].type, &ctx->line_number);
    else left_result = evaluate_comparison_numeric(left_first_number, left_second_number, tokens->token[2].type, &ctx->line_number);

    resolve_value(&tokens->token[5], &right_first_number, &right_first_is_number, &right_first_text, &is_right_string, table, ctx->line_number);
    resolve_value(&tokens->token[7], &right_second_number, &right_second_is_number, &right_second_text, &is_right_string, table, ctx->line_number);

    if(is_right_string) {
        if(right_first_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[5].text, NULL, '\0'); exit(1); }

        if(right_second_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[7].text, NULL, '\0'); exit(1); }
    }
    else {
        if(!right_first_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[5].text, NULL, '\0'); exit(1); }

        if(!right_second_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[7].text, NULL, '\0'); exit(1); }
    }

    if((right_first_text != NULL && right_second_is_number) || (right_second_text != NULL && right_first_is_number)) {
        error_ez(E_COMPARE_INVALID_OPERANDS, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(is_right_string) right_result = evalute_comparison_srting(right_first_text, right_second_text, tokens->token[6].type, &ctx->line_number);
    else right_result = evaluate_comparison_numeric(right_first_number, right_second_number, tokens->token[6].type, &ctx->line_number);

    int condition = evalute_logical_op(left_result, right_result, &tokens->token[4], &ctx->line_number);

    if(tokens->token[8].type != TOK_THEN || tokens->token[9].type != TOK_END) {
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

void handle_bool_while(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;

    while(1) {
        int condition = 0;

        if(tokens->count == 6) {
            int left_bool = resolve_bool_value(&tokens->token[1], table, &ctx->line_number);
            int right_bool = resolve_bool_value(&tokens->token[3], table, &ctx->line_number);
            condition = evalute_logical_op(left_bool, right_bool, &tokens->token[2], &ctx->line_number);
        }
        else if(tokens->count == 4) {
            condition = resolve_bool_value(&tokens->token[1], table, &ctx->line_number);
        }
        else {
            error_ez(E_SYNTAX_WHILE_INVALID_BOOL_CONDITION, ctx->line_number, NULL, NULL, '\0');
            exit(1);
        }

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

                if (depth == 0) {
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

        if(!found_end) {
            error_ez(E_SYNTAX_WHILE_MISSING_END, ctx->line_number, NULL, NULL, '\0');
            exit(1);
        }

        ctx->next_line = loop_start;
        ctx->line_number = loop_start_line_number;
    }
}

void handle_comparsion_while(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;

    while(1) {
        double left_number = 0, right_number = 0;
        int left_is_number = 0, right_is_number = 0;

        const char *left_text = NULL;
        const char *right_text = NULL;
        int is_string = 0;

        int condition = 0;

        resolve_value(&tokens->token[1], &left_number, &left_is_number, &left_text, &is_string, table, ctx->line_number);
        resolve_value(&tokens->token[3], &right_number, &right_is_number, &right_text, &is_string, table, ctx->line_number);

        if(is_string) {
            if(left_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[1].text, "\0", '\0'); exit(1); }

            if(right_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[3].text, "\0", '\0'); exit(1); }
        }
        else {
            if(!left_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[1].text, "\0", '\0'); exit(1); }

            if(!right_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[3].text, "\0", '\0'); exit(1); }
        }

        if((left_text != NULL && right_number) || (right_text != NULL && left_number)) {
            error_ez(E_COMPARE_INVALID_OPERANDS, ctx->line_number, NULL, NULL, '\0'); exit(1);
        }

        if(is_string) condition = evalute_comparison_srting(left_text, right_text, tokens->token[2].type, &ctx->line_number);
        else condition = evaluate_comparison_numeric(left_number, right_number, tokens->token[2].type, &ctx->line_number);

        if(tokens->token[4].type != TOK_DO) { error_ez(E_SYNTAX_WHILE_MISSING_DO, ctx->line_number, NULL, NULL, '\0'); exit(1); }

        if(tokens->token[5].type != TOK_END) { error_ez(E_SYNTAX_WHILE_INVALID_STRUCTURE, ctx->line_number, NULL, NULL, '\0'); exit(1); }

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

void handle_logical_while(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;

    while(1) {
        double left_first_number = 0, left_second_number = 0;
        int left_first_is_number = 0, left_second_is_number = 0;

        double right_first_number = 0, right_second_number = 0;
        int right_first_is_number = 0, right_second_is_number = 0;

        const char *left_first_text = NULL;
        const char *left_second_text = NULL;
        int is_left_string = 0;

        const char *right_first_text = NULL;
        const char *right_second_text = NULL;
        int is_right_string = 0;

        int left_result = 0, right_result = 0;

        resolve_value(&tokens->token[1], &left_first_number, &left_first_is_number, &left_first_text, &is_left_string, table,ctx->line_number);
        resolve_value(&tokens->token[3], &left_second_number, &left_second_is_number, &left_second_text, &is_left_string, table, ctx->line_number);

        if(is_left_string) {
            if(left_first_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[1].text, NULL, '\0'); exit(1); }

            if(left_second_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[3].text, NULL, '\0'); exit(1); }
        }
        else {
            if(!left_first_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[1].text, NULL, '\0'); exit(1); }

            if(!left_second_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[3].text, NULL, '\0'); exit(1); }
        }

        if((left_first_text != NULL && left_second_is_number) || (left_second_text != NULL && left_first_is_number)) {
            error_ez(E_COMPARE_INVALID_OPERANDS, ctx->line_number, NULL, NULL, '\0'); exit(1);
        }

        if(is_left_string) left_result = evalute_comparison_srting(left_first_text, left_second_text, tokens->token[2].type, &ctx->line_number);
        else left_result = evaluate_comparison_numeric(left_first_number, left_second_number, tokens->token[2].type, &ctx->line_number);

        resolve_value(&tokens->token[5], &right_first_number, &right_first_is_number, &right_first_text, &is_right_string, table, ctx->line_number);
        resolve_value(&tokens->token[7], &right_second_number, &right_second_is_number, &right_second_text, &is_right_string, table, ctx->line_number);

        if(is_right_string) {
            if(right_first_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[5].text, NULL, '\0'); exit(1); }

            if(right_second_text == NULL) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[7].text, NULL, '\0'); exit(1); }
        }
        else {
            if(!right_first_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[5].text, NULL, '\0'); exit(1); }

            if(!right_second_is_number) { error_ez(E_COMPARE_UNDEFINED_IDENTIFIER, ctx->line_number, tokens->token[7].text, NULL, '\0'); exit(1); }
        }

        if((right_first_text != NULL && right_second_is_number) || (right_second_text != NULL && right_first_is_number)) {
            error_ez(E_COMPARE_INVALID_OPERANDS, ctx->line_number, NULL, NULL, '\0'); exit(1);
        }

        if(is_right_string) right_result = evalute_comparison_srting(right_first_text, right_second_text, tokens->token[6].type, &ctx->line_number);
        else right_result = evaluate_comparison_numeric(right_first_number, right_second_number, tokens->token[6].type, &ctx->line_number);

        int condition = evalute_logical_op(left_result, right_result, &tokens->token[4], &ctx->line_number);

        if(tokens->token[8].type != TOK_DO) { error_ez(E_SYNTAX_WHILE_MISSING_DO, ctx->line_number, NULL, NULL, '\0'); exit(1); }

        if(tokens->token[9].type != TOK_END) { error_ez(E_SYNTAX_WHILE_INVALID_STRUCTURE, ctx->line_number, NULL, NULL, '\0'); exit(1); }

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

void handle_simple_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;
    int found_break = 0;
    
    int repeat_count = get_repeat_value(&tokens->token[1], table, ctx->line_number);

    if(tokens->token[2].type != TOK_TIMES) {
        error_ez(E_SYNTAX_REPEAT_MISSING_TIMES, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(tokens->token[3].type != TOK_END) {
        error_ez(E_SYNTAX_REPEAT_INVALID_STRUCTURE, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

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

void handle_arthmetic_repeat(const TokenList *tokens, Context *ctx, SymbolTable *table) {
    int loop_start = ctx->next_line;
    int loop_start_line_number = ctx->line_number;
    int found_break = 0;
    
    int left_count = get_repeat_value(&tokens->token[1], table, ctx->line_number);
    int right_count = get_repeat_value(&tokens->token[3], table, ctx->line_number);

    int repeat_count = 0;

    switch(tokens->token[2].type) {
        case TOK_PLUS : repeat_count = left_count + right_count; break;
        case TOK_MINUS : repeat_count = left_count - right_count; break;
        case TOK_STAR : repeat_count = left_count * right_count; break;
        case TOK_SLASH : repeat_count = left_count / right_count; break;
        case TOK_MODULO : {
            if (right_count == 0) { error_ez(E_RUNTIME_DIV_BY_ZERO, ctx->line_number, NULL, NULL, '\0'); exit(1); }
            
            repeat_count = left_count % right_count;
            break;
        }
        default : error_ez(E_SYNTAX_REPEAT_INVALID_EXPRESSION, ctx->line_number, NULL, NULL, '\0'); exit(1);
    }

    if(tokens->token[4].type != TOK_TIMES) { error_ez(E_SYNTAX_REPEAT_MISSING_TIMES, ctx->line_number, NULL, NULL, '\0'); exit(1); }

    if(tokens->token[5].type != TOK_END) { error_ez(E_SYNTAX_REPEAT_INVALID_STRUCTURE, ctx->line_number, NULL, NULL, '\0'); exit(1); }
    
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

int get_repeat_value(const Token *count_token, SymbolTable *table, int line_number) {
    if(count_token->type == TOK_NUMBER) return floor_repeat_count(count_token->number_value);
    
    if(count_token->type == TOK_IDENTIFIER) {
        Variable *variable = find_token_variable(table, count_token);

        if(variable == NULL) {
            error_ez(E_NAME_NOT_DEFINED, line_number, count_token->text, NULL, '\0'); exit(1);
        }

        if(variable->type == TOK_WHOLE) {
            return variable->value.whole;
        }

        if(variable->type == TOK_REAL) {        // repeat r times with r = 2.5 runs 2 times
            return floor_repeat_count(variable->value.real);
        }
    }

    error_ez(E_TYPE_REPEAT_NON_NUMERIC, line_number, NULL, NULL, '\0'); exit(1);       // a string, bool or symbol count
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

int resolve_bool_value(const Token *token, SymbolTable *table, int *line_number) {
    int bool_value = 0;

    if(token->type == TOK_NUMBER) {
        bool_value = token->number_value;

        if(!(bool_value == 0 || bool_value == 1)) {
            error_ez(E_TYPE_INVALID_NUMERIC_BOOL, *line_number, "\0", "\0", '\0');
            exit(1);
        }

        return bool_value;
    }

    if(token->type == TOK_IDENTIFIER) {
        Variable *variable = find_token_variable(table, token);

        if(variable != NULL && variable->type == TOK_BOOL) {
            return variable->value.boolean;
        }

        error_ez(E_LOGICAL_BOOL_NOT_DECLARED, *line_number, token->text, NULL, '\0'); exit(1);
    }

    error_ez(E_LOGICAL_INVALID_OPERAND, *line_number, NULL, NULL, '\0'); exit(1);
}

int evaluate_comparison_numeric(double left, double right, TokenType operator_type, int *line_number) {
    switch(operator_type) {
        case TOK_EQUAL_EQUAL : return (left == right);
        case TOK_NOT_EQUAL : return (left != right);
        case TOK_GREATER : return (left > right);
        case TOK_LESS : return (left < right);
        case TOK_GREATER_EQUAL : return (left >= right);
        case TOK_LESS_EQUAL : return (left <= right);
        default : error_ez(E_COMPARE_INVALID_OPERATION, *line_number, "\0", "\0", '\0'); exit(1);
    }

    return 0;
}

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

int evalute_logical_op(int left, int right, const Token *operator_token, int *line_number) {
    switch(operator_token->type) {
        case TOK_AND : return (left && right);
        case TOK_OR : return (left || right);
        default : error_ez(E_LOGICAL_INVALID_OPERATOR, *line_number, operator_token->text, "\0", '\0'); exit(1);
    }

    return 0;
}

void resolve_value(const Token *token, double *out_num, int *found_num, const char **out_str, int *is_string, SymbolTable *table,int line_number) {

    *out_str = NULL;
    *found_num = 0;
    *is_string = 0;

    if(token->type == TOK_STRING) {
        *out_str = token->text;
        *is_string = 1;
        return;
    }
    else if(token->type == TOK_NUMBER) {
        *out_num = token->number_value;
        *found_num = 1;
        return;
    }
    else if(token->type == TOK_CHAR) {
        *out_num = (double)token->text[0];
        *found_num = 1;
        return;
    }
    else if(token->type == TOK_TRUE) {
        *out_num = 1.0;
        *found_num = 1;
        return;
    }
    else if(token->type == TOK_FALSE) {
        *out_num = 0.0;
        *found_num = 1;
        return;
    }
    else if(token->type == TOK_IDENTIFIER) {
        Variable *variable = find_token_variable(table, token);

        if(variable != NULL) {
            switch(variable->type) {
                case TOK_STRING_TYPE:
                    *out_str = variable->value.string;
                    *is_string = 1;
                    return;
                
                case TOK_WHOLE:
                    *out_num = variable->value.whole;
                    *found_num = 1;
                    return;
                
                case TOK_REAL:
                    *out_num = variable->value.real;
                    *found_num = 1;
                    return;

                case TOK_SYMBOL:
                    *out_num = (double)variable->value.symbol;
                    *found_num = 1;
                    return;
                
                case TOK_BOOL:
                    *out_num = variable->value.boolean;
                    *found_num = 1;
                    return;
                    
                default: break;
            }
        }

        error_ez(E_NAME_NOT_DEFINED, line_number, token->text, NULL, '\0'); exit(1);
    }

    error_ez(E_LOGICAL_INVALID_OPERAND, line_number, NULL, NULL, '\0'); exit(1);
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

    while(1) {
        // the condition is calculated again on every pass, because the lines inside the loop change its variables
        if(!is_bool_node(tokens->expression, tokens->expression->root, table)) {      // while a + 1 do: the condition must be true/false
            error_ez(E_SYNTAX_WHILE_INVALID_CONDITION, ctx->line_number, NULL, NULL, '\0'); exit(1);
        }

        int condition = evaluate_node(tokens->expression, tokens->expression->root, TOK_BOOL, table, ctx->line_number) != 0;

        if(tokens->token[tokens->count - 2].type != TOK_DO) { error_ez(E_SYNTAX_WHILE_MISSING_DO, ctx->line_number, NULL, NULL, '\0'); exit(1); }     // nothing may come after 'do'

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
