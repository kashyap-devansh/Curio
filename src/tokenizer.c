#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "tokenizer.h"

void add_token(TokenList *list, TokenType type, const char *text) {
    Token *new_token = &list->token[list->count++];
    new_token->type = type;
    strcpy(new_token->text, text);

    if(type == TOK_NUMBER) {    // convert the text to numbers now, so they are not converted again every time the line runs
        new_token->whole_value = atoi(text);
        new_token->real_value = atof(text);
    }
    else {
        new_token->whole_value = 0;
        new_token->real_value = 0.0;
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

TokenList tokenize_line(const char *line) {
    TokenList list;
    list.count = 0;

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

        if(line[position] == '\"') {       // Tokenize strings
            position++;
            
            char string_text[300];
            int length = 0;

            while(line[position] != '\"' && line[position] != '\0') {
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

        if(isdigit(line[position]) || (line[position] == '-' && isdigit(line[position + 1]))) {      // Temp fix for -ve but need to change later
            char number_text[100];
            int length = 0;

            if(line[position] == '-') {
                number_text[length++] = line[position++];
            }

            while(isdigit(line[position])) {
                number_text[length++] = line[position++];
            }

            if(line[position] == '.') {
                number_text[length++] = line[position++];
                if(!isdigit(line[position])) {
                    position -= 1;
                    number_text[--length] = '\0';
                    add_token(&list, TOK_NUMBER, number_text);
                    continue;
                }

                while(isdigit(line[position])) {
                    number_text[length++] = line[position++];
                }
            }
            number_text[length] = '\0';

            add_token(&list, TOK_NUMBER, number_text);
            continue;
        }

        if(isalpha(line[position]) || line[position] == '_') {        // Tokenize Identifier name
            char word[100];
            int length = 0;

            while(isalnum(line[position]) || line[position] == '_') {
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
            case '.': add_token(&list, TOK_DOT, "."); break;
            //default : printf("Unknown character: %c\n", line[position]);
        }
        position++;
    }

    add_token(&list, TOK_END, "");
    return list;
}