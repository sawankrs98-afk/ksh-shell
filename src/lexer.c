#include "lexer.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
static bool push_token(TokenVec *vec, Token token) {
    // if the vector is not there we make the vector. 
    // if we reach the max limit we gotta realloc the things.
    if(vec->curr_length == vec -> max_limit) {
        if(vec -> max_limit > SIZE_MAX / (sizeof(Token) * 2)) {
            return false; 
        }
        size_t new_limit = vec -> max_limit;
        if(new_limit == 0) new_limit = 8;
        else new_limit = new_limit * 2; 
        Token *temp = realloc(vec -> data, new_limit * sizeof(Token));

        if(temp == NULL) {
            return false;
        }

        // realloc worked
        vec -> data = temp; 
        vec -> max_limit = new_limit;
    }

    vec -> data[vec -> curr_length] = token;
    vec -> curr_length++;
    return true;
}

static TokenKind operator_at(const char *s, size_t *width) {
    // default value.
    *width = 1;

    // now we match the args to see if the width is more.
    switch (s[0]) {
        case '|' :
            if(s[1] == '|') {
                *width = 2;
                return TOKEN_OR;
            }
            return TOKEN_PIPE;
        case '&' :
            if(s[1] == '&') {
                *width = 2;
                return TOKEN_AND;
            } 

            return TOKEN_BACKGROUND;
        case '>' :
            if(s[1] == '>') {
                *width = 2;
                return TOKEN_APPEND;
            }

            return TOKEN_OUT;

        case '<' :
            return TOKEN_IN;
        
        case ';' :
            return TOKEN_SEMICOLON;

        default: 
            *width = 0;
            return TOKEN_WORD;
    }
}

const char *lex(const char *input, TokenVec *out) {
    // start from the beginning.
    size_t i = 0;
    // this is what we will return.
    // if encounter error
    // put something in it
    // and at last return it
    // if NULL then out has evrything
    // else there was some issue
    // pass the error to stderr.
    const char *err = NULL;

    // init the out vector.
    out -> curr_length = 0;

    while(input[i] != '\0') {
        char ch = input[i];
        // move on to next token until it comes.
        if(ch == ' ' || ch == '\t') {
            i++;
            continue;
        }
        // mark the start of the word.
        size_t start = i;
        size_t width = 1;

        TokenKind kind = operator_at(input + i, &width);

        // Case A -> operator. if length is greater than 0 
        // then it is a word 
        // can be 1 or 2.
        if(width > 0) {
            // packaging the token
            // no need to store the token
            // just the length and the type of thing
            i += width;
        } else {
            // this is our *State*
            // it can be in 3 *states*
            // quote -> \0 -> unquoted.
            // quote -> ' -> single quote was opened.
            // quote -> " -> double quote was opened.
            char quote = '\0';

            // entering the word loop
            while(input[i] != '\0') {
                ch = input[i];
                // Case 1 -> if quote is NULL and 
                // any of the things found.
                if (!quote && (ch == ' ' || ch == '\t' || strchr("|&<>;", ch))) {
                    break;
                }

                else if(ch == '\\' && quote != '\'') {
                    // finished at the '\\'
                    if(input[i + 1] == '\0') {
                        err = "Trailing escape";
                        goto fail;
                    }
                    i += 2;
                    continue;
                }
                
                else if(quote == ch) {
                    quote = '\0';
                }

                else if(quote == '\0' && (ch == '\'' || ch == '"')) {
                    quote = ch;
                }
                i++;
            }
            
            if(quote != '\0') {
                err = "Unclosed quote";
                goto fail;
            }
        }
        

        Token tkn = {
            .kind = kind,
            .start = start,
            .length = i - start
        };

        if(!push_token(out, tkn)) {
            err = "Memory allocation failed for the vector.";
            goto fail;
        }
    }
    // worked.
    return NULL;

    fail :
        out -> curr_length = 0;
        return err;
}

