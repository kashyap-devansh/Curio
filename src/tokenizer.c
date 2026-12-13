#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "tokenizer.h"
#include "error.h"

void add_token(TokenList *list, TokenType type, const char *text) {
    Token *new_token = &list->token[list->count++];
    new_token->type = type;
    new_token->variable = NULL;
    strcpy(new_token->text, text);

    if(type == TOK_NUMBER) {    // convert the text to numbers now, so they are not converted again every time the line runs
        new_token->number_value = atof(text);
    }
    else {
        new_token->number_value = 0.0;
    }
};

static const Keyword keyword_table[] = {
    {"print", TOK_PRINT},
    {"take", TOK_TAKE},
    {"make", TOK_MAKE},
    {"set", TOK_SET},

    {"whole", TOK_WHOLE},
    {"real", TOK_REAL},
    {"symbol", TOK_SYMBOL},
    {"string", TOK_STRING_TYPE},
    {"bool", TOK_BOOL},

    {"true", TOK_TRUE},
    {"false", TOK_FALSE},

    {"if", TOK_IF},
    {"then", TOK_THEN},
    {"else", TOK_ELSE},
    {"elseif", TOK_ELSE_IF},
    {"endif", TOK_END_IF},

    {"while", TOK_WHILE_LOOP},
    {"do", TOK_DO},
    {"endwhile", TOK_END_WHILE},

    {"repeat", TOK_REPEAT_LOOP},
    {"times", TOK_TIMES},
    {"endrepeat", TOK_END_REPEAT},

    {"break", TOK_BREAK},
    {"continue", TOK_CONTINUE},

    {"and", TOK_AND},           // same as &&
    {"or", TOK_OR},             // same as ||
    {"not", TOK_NOT_WORD},      // like !, but weaker than comparisons
};

int is_keyword(const char *word, TokenType *out_type) {
    int keyword_count = sizeof(keyword_table) / sizeof(keyword_table[0]);

    for(int i = 0; i < keyword_count; i++) {
        if(strcmp(word, keyword_table[i].word) == 0) {
            *out_type = keyword_table[i].token;
            return 1;
        }
    }

    return 0;
}

// 1 if the '-' at this position is the sign of a negative number, 0 if it is the minus operator
static int is_negative_sign(const char *line, int position, const TokenList *list) {
    if(line[position] != '-' || !isdigit(line[position + 1])) {
        return 0;       // a sign must be directly followed by a digit: -5
    }

    if(list->count == 0) {
        return 1;       // nothing before it: -5 ...
    }

    switch(list->token[list->count - 1].type) {
        case TOK_NUMBER:
        case TOK_IDENTIFIER:
        case TOK_STRING:
        case TOK_CHAR:
        case TOK_TRUE:
        case TOK_FALSE:
        case TOK_RBRACE:
        case TOK_RPAREN:
            return 0;   // after a value it is subtraction: 10-5, a -5, (a) -5
        default:
            return 1;   // after an operator, '=' or a keyword it is a sign: = -5, + -5, > -5, repeat -5
    }
}

TokenList tokenize_line(const char *line, int line_number) {
    TokenList list;
    list.count = 0;
    list.expression = NULL;

    int position = 0;
    int line_length = strlen(line);

    while(position < line_length) {
        if(isspace(line[position])) {
            position++;
            continue;
        }

        if(line[position] == '#') {     // Comment: ignore everything after '#'
            break;
        }

        if(list.count >= MAX_TOKENS - 1) {      // keep the last place for the TOK_END token
            error_ez(E_TOKEN_TOO_MANY_TOKENS, line_number, NULL, NULL, '\0');
            exit(1);
        }

        if(line[position] == '\"') {       // Tokenize strings
            position++;
            
            char string_text[MAX_TOKEN_LENGTH];
            int length = 0;

            while(line[position] != '\"' && line[position] != '\0') {
                if(length >= MAX_TOKEN_LENGTH - 1) {     // no room left in Token.text
                    error_ez(E_TOKEN_TOO_LONG, line_number, NULL, NULL, '\0');
                    exit(1);
                }

                string_text[length++] = line[position++];
            }
            string_text[length] = '\0';

            if(line[position] == '\"') {
                position++;
            }

            add_token(&list, TOK_STRING, string_text);
            continue;
        }

        if(line[position] == '\'') {       // TOkenize char
            position++;

            char char_text[2];
            char_text[0] = line[position];
            char_text[1] = '\0';
            position++;

            if(line[position] == '\'') {
                position++;
            }

            add_token(&list, TOK_CHAR, char_text);
            continue;
        }

        if(isdigit(line[position]) || is_negative_sign(line, position, &list)) {      // Tokenize numbers, with their '-' sign if they have one
            char number_text[MAX_TOKEN_LENGTH];
            int length = 0;

            if(line[position] == '-') {
                number_text[length++] = line[position++];
            }

            while(isdigit(line[position])) {
                if(length >= MAX_TOKEN_LENGTH - 1) {     // no room left in Token.text
                    error_ez(E_TOKEN_TOO_LONG, line_number, NULL, NULL, '\0');
                    exit(1);
                }

                number_text[length++] = line[position++];
            }

            if(line[position] == '.') {
                if(length >= MAX_TOKEN_LENGTH - 1) {     // no room left in Token.text
                    error_ez(E_TOKEN_TOO_LONG, line_number, NULL, NULL, '\0');
                    exit(1);
                }

                number_text[length++] = line[position++];
                if(!isdigit(line[position])) {
                    position -= 1;
                    number_text[--length] = '\0';
                    add_token(&list, TOK_NUMBER, number_text);
                    continue;
                }

                while(isdigit(line[position])) {
                    if(length >= MAX_TOKEN_LENGTH - 1) {     // no room left in Token.text
                        error_ez(E_TOKEN_TOO_LONG, line_number, NULL, NULL, '\0');
                        exit(1);
                    }

                    number_text[length++] = line[position++];
                }
            }
            number_text[length] = '\0';

            add_token(&list, TOK_NUMBER, number_text);
            continue;
        }

        if(isalpha(line[position]) || line[position] == '_') {        // Tokenize Identifier name
            char word[MAX_TOKEN_LENGTH];
            int length = 0;

            while(isalnum(line[position]) || line[position] == '_') {
                if(length >= MAX_TOKEN_LENGTH - 1) {     // no room left in Token.text
                    error_ez(E_TOKEN_TOO_LONG, line_number, NULL, NULL, '\0');
                    exit(1);
                }

                word[length++] = line[position++];
            }
            word[length] = '\0';

            TokenType keyword_type;
            if(is_keyword(word, &keyword_type)) {
                add_token(&list, keyword_type, word);
            }
            else {
                add_token(&list, TOK_IDENTIFIER, word);
            }

            continue;
        }

        if(line[position] == '=' && line[position + 1] == '=') {      // Tokenize ==
            add_token(&list, TOK_EQUAL_EQUAL, "==");
            position += 2;
            continue;
        }

        if(line[position] == '!' && line[position + 1] == '=') {      // Tokenize !=
            add_token(&list, TOK_NOT_EQUAL, "!=");
            position += 2;
            continue;
        }

        if(line[position] == '>' && line[position + 1] == '=') {      // Tokenize >=
            add_token(&list, TOK_GREATER_EQUAL, ">=");
            position += 2;
            continue;
        }

        if(line[position] == '<' && line[position + 1] == '=') {      // Tokenize <=
            add_token(&list, TOK_LESS_EQUAL, "<=");
            position += 2;
            continue;
        }

        if(line[position] == '&' && line[position + 1] == '&') {      // Tokenize &&
            add_token(&list, TOK_AND, "&&");
            position += 2;
            continue;
        }

        if(line[position] == '|' && line[position + 1] == '|') {      // Tokenize ||
            add_token(&list, TOK_OR, "||");
            position += 2;
            continue;
        }

        if(line[position] == '!') {      // Tokenize !
            add_token(&list, TOK_NOT, "!");
            position++;
            continue;
        }

        switch(line[position]) {
            case '=': add_token(&list, TOK_EQUAL, "="); break;
            case '+': add_token(&list, TOK_PLUS, "+"); break;
            case '-': add_token(&list, TOK_MINUS, "-"); break;
            case '*': add_token(&list, TOK_STAR, "*"); break;
            case '/': add_token(&list, TOK_SLASH, "/"); break;
            case '%': add_token(&list, TOK_MODULO, "%"); break;
            case '>': add_token(&list, TOK_GREATER, ">"); break;
            case '<': add_token(&list, TOK_LESS, "<"); break;
            case '{': add_token(&list, TOK_LBRACE, "{"); break;
            case '}': add_token(&list, TOK_RBRACE, "}"); break;
            case '(': add_token(&list, TOK_LPAREN, "("); break;
            case ')': add_token(&list, TOK_RPAREN, ")"); break;
            case '.': add_token(&list, TOK_DOT, "."); break;
            //default : printf("Unknown character: %c\n", line[position]);
        }
        position++;
    }

    add_token(&list, TOK_END, "");
    return list;
}
