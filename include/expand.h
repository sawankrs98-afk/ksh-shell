#ifndef MAIN_EXPAND_H
#define MAIN_EXPAND_H

#include "lexer.h"
#include "parser.h"

char *expand_word(const char *input, Token token);
char **build_argv(const char *input, const Command *cmd);
void free_argv(char **argv);

#endif