#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#pragma once

#include "Hashmap_C.h"
#include "slice_C.h"

typedef enum {
    TOKEN_EOF,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_STAR,
    TOKEN_SLASH,
    TOKEN_MOD,
    TOKEN_TERNARY,
    TOKEN_COLON,
    TOKEN_ASSIGN,
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_RETURN,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_SEMICOLON,
    TOKEN_LESS_EQUAL,
    TOKEN_LESS,
    TOKEN_GREATER_EQUAL,
    TOKEN_GREATER,
    TOKEN_EQUAL_EQUAL,
    TOKEN_NOT_EQUAL,
    TOKEN_LOGICAL_AND,
    TOKEN_LOGICAL_OR,
    TOKEN_PLUS_PLUS,
    TOKEN_MINUS_MINUS,
    TOKEN_COMMA,
    TOKEN_BITWISE_AND,
    TOKEN_BITWISE_OR,
    TOKEN_BITWISE_XOR,
    TOKEN_LEFT_SHIFT,
    TOKEN_RIGHT_SHIFT,
    TOKEN_FUN,
    TOKEN_COMMENT,
    TOKEN_DECLARE,
    TOKEN_PRINT,
    TOKEN_AT
    //TOKEN_IT
} TokenType;

typedef struct Token{
    TokenType type;
    Slice slice;
    uint64_t value;
} Token;

typedef struct Interpreter {
    char* const program;
    char* current;
    HashMap* symbol_table;
} Interpreter;

typedef struct KeywordHash {
    size_t hash;
    TokenType type;
} KeywordHash;

typedef struct {
    Token* tokens;
    size_t index;
    size_t capacity;
    size_t size;
} TokenArray;

void init_token_array(TokenArray* array) {
    array->index = 0;
    array->capacity = 16;
    array->size = 0;
    array->tokens = (Token*)malloc(array->capacity * sizeof(Token));
    if (!array->tokens) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }
}

void append_token(TokenArray* array, Token token) {
    if (array->index >= array->capacity) {
        array->capacity *= 2;
        array->tokens = (Token*)realloc(array->tokens, array->capacity * sizeof(Token));
        if (!array->tokens) {
            fprintf(stderr, "Memory reallocation failed\n");
            exit(1);
        }
    }
    array->tokens[array->index++] = token;
    array->size++;
}

KeywordHash keyword_hashes[7];

KeywordHash* create_keyword_hashes() {
    KeywordHash keyword_hashes_temp[] = {
        {hash1(&(Slice){"if", 2}), TOKEN_IF},
        {hash1(&(Slice){"else", 4}), TOKEN_ELSE},
        {hash1(&(Slice){"while", 5}), TOKEN_WHILE},
        {hash1(&(Slice){"return", 6}), TOKEN_RETURN},
        {hash1(&(Slice){"fun", 3}), TOKEN_FUN},
        {hash1(&(Slice){"declare", 7}), TOKEN_DECLARE},
        {hash1(&(Slice){"print", 5}), TOKEN_PRINT}
    };

    memcpy(keyword_hashes, keyword_hashes_temp, sizeof(keyword_hashes_temp));

    return keyword_hashes;
}

Slice parse_identifier(Interpreter* interp) {
    char* start = interp->current;
    while (isalnum(*interp->current)) {
        interp->current++;
    }
    return make_slice(start, interp->current - start);
}

Token next_token(Interpreter* interp) {
    while (*interp->current) {
        if (isspace(*interp->current)) {
            interp->current++;
            continue;
        }

        // Comments
        if (*interp->current == '/' && *(interp->current + 1) == '/') {
            while (*interp->current && *interp->current != '\n') {
                interp->current++;
            }
            continue;
        }
        
        //Literals
        if (isdigit(*interp->current)) {
            char* start = interp->current;
            uint64_t value = strtoul(interp->current, (char**)&interp->current, 10);
            return (Token){TOKEN_NUMBER, make_slice(start, interp->current - start), value};
        }

        // if (*interp->current == 'i' && *(interp->current + 1) == 't') {
        //     interp->current += 2;
        //     return (Token){TOKEN_IT, make_slice("it", 2), 0};
        // }
        
        //Identifier
        if (isalpha(*interp->current)) {
            Slice identifier = parse_identifier(interp);
            size_t identifier_hash = hash1(&identifier);

            for (size_t i = 0; i < sizeof(keyword_hashes) / sizeof(KeywordHash); i++) {
                if (identifier_hash == keyword_hashes[i].hash) {
                    return (Token){keyword_hashes[i].type, identifier, 0};
                }
            }
            return (Token){TOKEN_IDENTIFIER, identifier, 0};
        }
        
        // Multi-character
        if (*interp->current == '<' && *(interp->current + 1) == '=') {
            interp->current += 2;
            return (Token){TOKEN_LESS_EQUAL, make_slice("<=", 2), 0};
        }
        if (*interp->current == '>' && *(interp->current + 1) == '=') {
            interp->current += 2;
            return (Token){TOKEN_GREATER_EQUAL, make_slice(">=", 2), 0};
        }
        if (*interp->current == '=' && *(interp->current + 1) == '=') {
            interp->current += 2;
            return (Token){TOKEN_EQUAL_EQUAL, make_slice("==", 2), 0};
        }
        if (*interp->current == '!' && *(interp->current + 1) == '=') {
            interp->current += 2;
            return (Token){TOKEN_NOT_EQUAL, make_slice("!=", 2), 0};
        }
        if (*interp->current == '&' && *(interp->current + 1) == '&') {
            interp->current += 2;
            return (Token){TOKEN_LOGICAL_AND, make_slice("&&", 2), 0};
        }
        if (*interp->current == '+' && *(interp->current + 1) == '+') {
            interp->current += 2;
            return (Token){TOKEN_PLUS_PLUS, make_slice("++", 2), 0};
        }
        if (*interp->current == '-' && *(interp->current + 1) == '-') {
            interp->current += 2;
            return (Token){TOKEN_MINUS_MINUS, make_slice("--", 2), 0};
        }
        if (*interp->current == '|' && *(interp->current + 1) == '|') {
            interp->current += 2;
            return (Token){TOKEN_LOGICAL_OR, make_slice("||", 2), 0};
        }
        if (*interp->current == '<' && *(interp->current + 1) == '<') {
            interp->current += 2;
            return (Token){TOKEN_LEFT_SHIFT, make_slice("<<", 2), 0};
        }
        if (*interp->current == '>' && *(interp->current + 1) == '>') {
            interp->current += 2;
            return (Token){TOKEN_RIGHT_SHIFT, make_slice(">>", 2), 0};
        }
        
        // Single Character
        switch (*interp->current) {
            case '+': interp->current++; return (Token){TOKEN_PLUS, make_slice("+", 1), 0};
            case '-': interp->current++; return (Token){TOKEN_MINUS, make_slice("-", 1), 0};
            case '*': interp->current++; return (Token){TOKEN_STAR, make_slice("*", 1), 0};
            case '/': interp->current++; return (Token){TOKEN_SLASH, make_slice("/", 1), 0};
            case '@': interp->current++; return (Token){TOKEN_AT, make_slice("@", 1), 0};
            case '=': interp->current++; return (Token){TOKEN_ASSIGN, make_slice("=", 1), 0};
            case '<': interp->current++; return (Token){TOKEN_LESS, make_slice("<", 1), 0};
            case '>': interp->current++; return (Token){TOKEN_GREATER, make_slice(">", 1), 0};
            case '(': interp->current++; return (Token){TOKEN_LPAREN, make_slice("(", 1), 0};
            case ')': interp->current++; return (Token){TOKEN_RPAREN, make_slice(")", 1), 0};
            case '{': interp->current++; return (Token){TOKEN_LBRACE, make_slice("{", 1), 0};
            case '}': interp->current++; return (Token){TOKEN_RBRACE, make_slice("}", 1), 0};
            case ';': interp->current++; return (Token){TOKEN_SEMICOLON, make_slice(";", 1), 0};
            case ',': interp->current++; return (Token){TOKEN_COMMA, make_slice(",", 1), 0};
            case '&': interp->current++; return (Token){TOKEN_BITWISE_AND, make_slice("&", 1), 0};
            case '|': interp->current++; return (Token){TOKEN_BITWISE_OR, make_slice("|", 1), 0};
            case '^': interp->current++; return (Token){TOKEN_BITWISE_XOR, make_slice("^", 1), 0};
            case '%': interp->current++; return (Token){TOKEN_MOD, make_slice("%", 1), 0};
            case '?': interp->current++; return (Token){TOKEN_TERNARY, make_slice("?", 1), 0};
            case ':': interp->current++; return (Token){TOKEN_COLON, make_slice(":", 1), 0};
        }
        
        printf("Unexpected character: %c\n", *interp->current);
    }
    return (Token){TOKEN_EOF, make_slice("", 0), 0};
}

TokenArray tokenize(Interpreter* interp) {
    TokenArray token_array;
    init_token_array(&token_array);

    Token token;
    do {
        token = next_token(interp);
        append_token(&token_array, token);
    } while (token.type != TOKEN_EOF);

    return token_array;
}

void free_token_array(TokenArray* array) {
    free(array->tokens);
    array->tokens = NULL;
    array->index = array->capacity = 0;
    array->size = 0;
}