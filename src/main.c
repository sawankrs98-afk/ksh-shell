#include <iso646.h>
#include <stddef.h>
#define _POSIX_C_SOURCE 200809L
#include<stdio.h>
#include <string.h>
int main(void) {
    // to take the input it is better to use the getline function
    char *input;
    size_t capacity;
    
    // making the array to store the input.

    while(1) {
        printf("ksh> ");
        // flushing the lines so that shows instantly.
        fflush(stdout); 

        ssize_t length = getline(&input, &capacity, stdin);
        if(length == -1) {
            if(!feof(stdin)) {
                perror("getline failed.");
                break;
            }
        }

        // reject if the input was somehow corrupted
        // and it has null bytes.
        if(memchr(input, '\0', (size_t)length)) {
            fprintf(stderr, "Invlaid input.\n");
            continue;
        }

        // the trailing newline
        if(length > 0 && input[length-1] == '\n') {
            input[--length] = '\0';
        }

        if(strcmp(input, "exit") == 0) {
            break;
        }

        if(length == 0) {
            continue;
        }
        
        printf("Command : %s \n", input);
    }

    return 0;
}