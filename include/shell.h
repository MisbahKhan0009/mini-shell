#ifndef MYSHELL_H
#define MYSHELL_H

#include <stddef.h>
#include <sys/types.h>

#define MAX_ARGS 64
#define MAX_COMMANDS 16
#define MAX_LINE 1024
#define MAX_HISTORY 100
#define MAX_JOBS 64

#define REDIR_INPUT 1
#define REDIR_OUTPUT 2

/* One command in a pipeline. */
typedef struct {
    char *argv[MAX_ARGS];
    int argc;
    char *input_file;
    char *output_file;
    int append;
} Command;

/* A complete parsed line, possibly containing multiple piped commands. */
typedef struct {
    Command commands[MAX_COMMANDS];
    int command_count;
    int background;
} Pipeline;

typedef struct {
    char history[MAX_HISTORY][MAX_LINE];
    size_t history_count;
    int should_exit;
} ShellState;

typedef struct {
    int id;
    pid_t pids[MAX_COMMANDS];
    int pid_count;
    int completed[MAX_COMMANDS];
    char command[MAX_LINE];
} Job;

typedef struct {
    Job jobs[MAX_JOBS];
    int count;
    int next_id;
} JobTable;

#endif
