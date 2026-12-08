#ifndef MAIN_LEXER_H
#define MAIN_LEXER_H

// #include <cstddef>
#include <stddef.h>

typedef  enum {
    TOKEN_WORD, // A NORMAL WORD
    TOKEN_PIPE, // A '|'
    TOKEN_IN,
    TOKEN_OUT,
    TOKEN_APPEND,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_BACKGROUND,
    TOKEN_SEMICOLON
} TokenKind;

// the struct for *each* token that we will store in our token vector.
typedef struct {
    TokenKind kind;
    size_t start;
    size_t length;
} Token;

// as each element of vector should be a pointer
// we will store the pointer to the token 
typedef struct {
    Token* data;
    size_t curr_length;
    size_t max_limit;
} TokenVec;

const char *lex(const char *input, TokenVec* out);

#endif