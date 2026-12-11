#define _POSIX_C_SOURCE 200809L

#include "executor.h"
#include "expand.h"
#include "parser.h"

#include <asm-generic/errno-base.h>
#include <errno.h>
#include <iso646.h>
#include <stddef.h>
#include <stdio.h>
#include <threads.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/types.h>
typedef struct {
    char **argv;
    pid_t pid;
} ExecCommands;

static int decode_status(int status) {
    if(WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }

    else if(WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }

    return 1;
}

static int wait_for_child(pid_t pid) {
    int status;
    while(waitpid(pid, &status, 0) == -1) {
        if(errno == EINTR) {
            continue;
        }
        else {
            perror("waitpid");
            return 1;
        }
    }

    return decode_status(status);
}

static void close_pipelines(int (*pipes)[2], size_t count) {
    for(size_t i=0;i<count;i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}

static void run_child(char **argv, int (*pipes)[2], size_t index, size_t command_count) {
    // the pipe is not the first pipe and hence
    if(index > 0) {
        int status = dup2(pipes[index-1][0], STDIN_FILENO);

        if(status == -1) {
            perror("dup2");
            _exit(1);
        }
    }

    // not the last command.
    if(index + 1 < command_count) {
        int status = dup2(pipes[index][1], STDOUT_FILENO);

        if(status == -1) {
            perror("dup2");
            _exit(1);
        }
    }

    close_pipelines(pipes, command_count - 1);

    execvp(argv[0], argv);

    int err = errno;
    perror(argv[0]);

    if(err == ENOENT) {
       _exit(127);
    }

    _exit(126);
}


int execute_pipeline(const char *input, const Pipeline *pipeline) {
    if(pipeline == NULL || pipeline -> length == 0) {
        return 0;
    }

    for(size_t i=0;i<pipeline -> length ; i++) {
        if(pipeline -> commands[i].redir_count > 0) {
            fprintf(stderr, "ksh : redirections not supported yet. \n");
            return 1;
        }

        if(pipeline ->commands[i].word_length == 0) {
            return 1;
        }
    }

    size_t n = pipeline -> length;
    size_t pipe_count = n - 1;

    ExecCommands *cmd =NULL;
    int (*pipes)[2] = NULL;

    size_t created_pipes = 0;
    size_t launched_children = 0;
    int exit_status = 1;


    // initing the commands.
    cmd = calloc(n, sizeof(ExecCommands));
    if(cmd == NULL) {
        perror("cmd calloc.");
        goto cleanup;
    }

    // making the null termianted strings from the commands in each pipeline.
    for(size_t i=0;i<n;i++){
        cmd[i].argv = build_argv(input, &pipeline -> commands[i]);

        if(cmd[i].argv == NULL) {
            goto cleanup;
        }
    }

    if(pipe_count > 0) {
        pipes = calloc(pipe_count, sizeof(*pipes));
        if(pipes == NULL) {
            perror("pipes calloc.");
            goto cleanup;
        }

        for(size_t i=0;i<pipe_count;i++){
            ssize_t status = pipe(pipes[i]);
            if(status == -1){
                perror("pipes pipe.");
                goto cleanup;
            }

            created_pipes++;
        }
    }

    for(size_t i=0;i<n;i++){
        pid_t pid = fork();
        if(pid == -1) {
            perror("fork");
            goto cleanup;
        }

        if(pid == 0) {
            run_child(cmd[i].argv, pipes, i, n);
        } else {
            cmd[i].pid = pid;
            launched_children++;
        }
    }

    close_pipelines(pipes, created_pipes);
    created_pipes = 0;

    for(size_t i=0;i<launched_children;i++){
        exit_status = wait_for_child(cmd[i].pid);
    }

    launched_children = 0;

    cleanup :
    if(created_pipes > 0) {
        close_pipelines(pipes, created_pipes);
    }
    if(launched_children > 0) {
        for(size_t i=0;i<launched_children;i++){
            kill(cmd[i].pid, SIGTERM);
            wait_for_child(cmd[i].pid);
        }
    }
    if(cmd != NULL) {
        for(size_t i=0;i<n;i++){
            free_argv(cmd[i].argv);
        }
        free(cmd);
    }

    free(pipes);


    return exit_status;
}


