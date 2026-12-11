#include "expand.h"
#include "parser.h"
#include <stddef.h>
#include<stdlib.h>
#include <string.h>

typedef enum {
    UNQUOATED,
    SINGLE_QUOTE,
    DOUBLE_QUOTE
} QuoteState;

void free_argv(char **argv) {
    if(argv == NULL) {
        return;
    }

    for(size_t i = 0; argv[i] != NULL; i++){
        free(argv[i]);
    }

    free(argv);
}

char *expand_word(const char *input, Token token) {
    // + 1 for the null termination.
    char *word = malloc(token.length + 1);
    if(word == NULL){
        return NULL;
    }
    QuoteState quote = UNQUOATED;
    size_t j = 0;
    for(size_t i=0;i<token.length;i++) {
        const char ch = input[token.start + i];
        switch (quote) {
            case UNQUOATED :
                // when it is '
                // mark quote dont copy and forward.
                if(ch == '\'') {
                    quote = SINGLE_QUOTE;
                }
                else if(ch == '"') {
                    quote = DOUBLE_QUOTE;
                }
                else if(ch == '\\') {
                    if(i+1 < token.length){
                        word[j++] = input[token.start + (++i)];
                    } else {
                        word[j++] = ch;
                    }
                }
                else {
                    word[j++] = ch;
                }
                break;

            case SINGLE_QUOTE : 
                if(ch == '\'') {
                    quote = UNQUOATED;
                }
                else {
                    word[j++] = ch;
                }
                break;

            case DOUBLE_QUOTE : 
                if(ch == '"') {
                    quote = UNQUOATED;
                }
                else if(ch == '\\') {
                    if(i + 1 < token.length) {
                        const char next = input[token.start + i + 1];
                        if(strchr("\"$\\`", next) != NULL) {
                            word[j++] = next;
                            i++;
                        } else {
                            word[j++] = ch;
                        }
                    } else {
                        word[j++] = ch;
                    }
                } else {
                    word[j++] = ch;
                }
                break;
        }
    }

    word[j] = '\0';
    return word;
}

char **build_argv(const char *input, const Command *cmd) {
    char **argv = calloc(cmd -> word_length + 1, sizeof(char *));
    if(argv == NULL) {
        return NULL;
    }
    for(size_t i=0;i<cmd -> word_length; i++) {
        argv[i] = expand_word(input, cmd -> words[i]);

        if(argv[i] == NULL) {
            free_argv(argv);
            return NULL;
        }
    }

    return argv;
}

