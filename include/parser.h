# ifndef MAIN_PARSER_H 
# define MAIN_PARSER_H

#include "lexer.h"
#include <stddef.h>

// this is for the storing the redirection
// now we wanna know
// in or out so TokenKind,
// and the targets folder.
typedef struct {
    TokenKind kind;
    Token target;
} Redirection;

// every command has 
// either the words
// or some redirs.
typedef struct {
    Token *words;
    size_t word_length;
    Redirection *redirs;
    size_t redir_count;
} Command;

// every pipeline has some
// commands.
typedef struct {
    Command *commands;
    size_t length;
} Pipeline;

const char *parse(const TokenVec *input_tokens, Pipeline *out);
void free_pipeline(Pipeline *pipeline);

#endif