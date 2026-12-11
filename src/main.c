#define _POSIX_C_SOURCE 200809L

#include "lexer.h"
#include "parser.h"
#include "executor.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h> // for ssize_t.
#include <stdlib.h> // for the free() func.

int main(void) {
  // to take the input it is better to use the getline function
  char *input = NULL;
  size_t capacity = 0;
  // final return value.
  int status = 0;

  // making the array to store the input.
  TokenVec vec = {0};
  
  while (1) {
    printf("ksh> ");
    // flushing the lines so that shows instantly.
    fflush(stdout);

    ssize_t length = getline(&input, &capacity, stdin);
    if (length == -1) {
      if (ferror(stdin) || !feof(stdin)) {
        perror("getline");
        status = 1;
      }
      break;
    }

    // reject if the input was somehow corrupted
    // and it has null bytes.
    if (memchr(input, '\0', (size_t)length)) {
      fprintf(stderr, "Invlaid input.\n");
      continue;
    }

    // the trailing newline
    if (length > 0 && input[length - 1] == '\n') {
      input[--length] = '\0';
    }

    if (strcmp(input, "exit") == 0) {
      break;
    }
    
    if (length == 0) {
      continue;
    }
    
    // now we parse the input using our lexer.
    const char *ch = lex(input, &vec);
    // there was some unused input so error.
    if(ch != NULL) {
        fprintf(stderr, "ksh : %s \n", ch);
        // but we dont break and move to take the next input.
        continue;
    }

    // now we will parse the tokens.
    Pipeline pipeline = {0}; 
    const char *parse_err = parse(&vec, &pipeline);
    if(parse_err != NULL) {
        fprintf(stderr, "ksh : %s\n", parse_err);
        free_pipeline(&pipeline);
        continue;
    }

    status = execute_pipeline(input, &pipeline);

    free_pipeline(&pipeline);
  }

  free(vec.data);
  free(input);

  return status;
}