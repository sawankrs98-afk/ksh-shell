#include "lexer.h"
#include "parser.h"
#include <stddef.h>
#include <threads.h>
#include <wchar.h>
#include <stdbool.h>
#include <stdlib.h>
// enum for the states in the parser.
typedef enum {
    STATE_EXPECT_CMD,
    STATE_IN_CMD,
    STATE_REDIR_NO_CMD,
    STATE_REDIR_IN_CMD
} ParseState;

// helper function to know if the redicrection is required.
static bool is_redirected(TokenKind kind) {
    return kind == TOKEN_IN || kind == TOKEN_OUT || kind == TOKEN_APPEND;
}


// function to free the pipeline without any memory issues.
void free_pipeline(Pipeline *pipeline) {
    if(pipeline == NULL) {
        return;
    }

    for(size_t i=0 ; i<pipeline ->length ; i++) {
        free(pipeline -> commands[i].words);
        free(pipeline -> commands[i].redirs);
    }

    free(pipeline -> commands);
    pipeline -> commands = NULL;
    pipeline -> length = 0;
}


// this is a parse command function which will 
// give a char *err string if error
// else returns NULL.
// the main pipeline command will have a goto fail 
// so this func just has to give 
static const char *parse_command(const Token *tokens, size_t n, Command *out) {
    const char *err = NULL;
    if(n == 0) {
        err = "No arguments passed to execute.";
        *out = (Command){0};
        return err;
    }

    // initing the out.
    *out = (Command){0};

    // now we will malloc the req size.
    out -> words = malloc(n * sizeof(Token));
    if(n / 2 > 0) {
        out -> redirs = malloc((n / 2) * sizeof(Redirection));
    }

    if(out -> words == NULL ||(out -> redirs == NULL && n / 2 > 0)) {
        err = "Malloc cannot be done.";
        free(out -> words);
        free(out -> redirs);
        *out = (Command){0};
        return err;
    }


    // starting the DFA loop
    ParseState state = STATE_EXPECT_CMD;
    TokenKind pending_redir;
    // now we have malloced.
    // now going through the input.
    for(size_t i=0;i<n;i++) {
        // starting state 
        switch(state) {
            case STATE_EXPECT_CMD :
                if(tokens[i].kind == TOKEN_WORD) {
                    out -> words[out -> word_length++] = tokens[i];
                    state = STATE_IN_CMD;
                }
                else if(is_redirected(tokens[i].kind)) {
                    pending_redir = tokens[i].kind;
                    state = STATE_REDIR_NO_CMD;
                }
                else {
                    free(out -> words);
                    free(out -> redirs);
                    *out = (Command){0};
                    err = "Invalid syntax, expected a command after the redirection";
                    return err;
                }
                break;

            case STATE_IN_CMD :
                if(tokens[i].kind == TOKEN_WORD) {
                    out -> words[out -> word_length++] = tokens[i];
                }
                else if(is_redirected(tokens[i].kind)) {
                    pending_redir = tokens[i].kind;
                    state = STATE_REDIR_IN_CMD;
                }
                else {
                    free(out -> words);
                    free(out -> redirs);
                    *out = (Command){0};
                    err = "Operator not supported yet.";
                    return err;
                }
                break;

            case STATE_REDIR_IN_CMD :
                if(tokens[i].kind == TOKEN_WORD) {
                    out -> redirs[out -> redir_count++] = (Redirection) {
                        .kind = pending_redir,
                        .target = tokens[i]
                    };
                    state = STATE_IN_CMD;
                }
                else {
                    free(out -> words);
                    free(out -> redirs);
                    *out = (Command){0};
                    err = "Invalid syntax, expected filename after redirection";
                    return err;
                }
                break;

            case STATE_REDIR_NO_CMD :
                if(tokens[i].kind == TOKEN_WORD) {
                    out -> redirs[out -> redir_count++] = (Redirection) {
                        .kind = pending_redir,
                        .target = tokens[i]
                    };
                    state = STATE_EXPECT_CMD;
                } 
                else {
                    free(out -> words);
                    free(out -> redirs);
                    *out = (Command){0};
                    err = "Invalid syntax, expected filename after redirection";
                    return err;
                }
                break;

            default :
                free(out -> words);
                free(out -> redirs);
                *out = (Command){0};
                err = "Unsupported.";
                return err;
        }
    }   

    // if the final state not reached.
    if(state == STATE_EXPECT_CMD) {
        free(out -> words);
        free(out -> redirs);
        *out = (Command){0};
        err = "Missing command.";
        return err;
    } else if(state == STATE_REDIR_IN_CMD || state == STATE_REDIR_NO_CMD) {
        free(out -> words);
        free(out -> redirs);
        *out = (Command){0};
        err = "Missing filename after redirection";
        return err;
    }

    // all checks passed.
    return NULL;
}

const char *parse(const TokenVec *input_tokens, Pipeline *out) {
   const char *err = NULL;
   out -> commands = NULL;
   out -> length = 0;

   if(input_tokens -> curr_length == 0) {
       return NULL;
   }

   // to allocate memory 
   // gotta know how many pipes are there.
   size_t pipe_length = 0;
   for(size_t i=0;i<input_tokens->curr_length;i++) {
       if(input_tokens -> data[i].kind == TOKEN_PIPE) {
           pipe_length++;
       }
   } 

   out -> commands = calloc(pipe_length + 1, sizeof(Command));
   if(out -> commands == NULL) {
       err = "Cannot allocate the commands due to an malloc issue.";
       return err;
   }

   // goinf through all the tokens
   // parsing them
   // if they parse fine
   // give err.
   // freeing the pipeline using the free_pipeline() function.
   size_t start = 0;
   for(size_t i=0 ; i<=input_tokens -> curr_length; i++) {
       if(i == input_tokens -> curr_length || input_tokens -> data[i].kind == TOKEN_PIPE) {
           // the slice of the input.
           size_t slice = i - start;
           if(slice == 0) {
               free_pipeline(out);
               if(start == input_tokens -> curr_length) err = "Expected command after the '|'";
               else err = "Unexpected '|'";

               return err;
           }
           // parsing it
           err = parse_command(&input_tokens -> data[start], slice, &out -> commands[out -> length]);
           if(err != NULL) {
               free_pipeline(out);
               return err;
           }
           out -> length++;
           start = i + 1;
       }
   }
   
   return err;
   
}