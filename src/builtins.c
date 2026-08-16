#include "builtins.h"

#include "jobs.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int is_builtin_name(const char *name)
{
    return name != NULL &&
           (strcmp(name, "cd") == 0 || strcmp(name, "exit") == 0 ||
            strcmp(name, "pwd") == 0 || strcmp(name, "history") == 0 ||
            strcmp(name, "jobs") == 0);
}

static int open_for_input(const char *path)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror(path);
        return -1;
    }
    return fd;
}

static int open_for_output(const char *path, int append)
{
    int flags = O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC);
    int fd = open(path, flags, 0644);
    if (fd < 0) {
        perror(path);
        return -1;
    }
    return fd;
}

static int redirect_builtin_stdio(const Command *command, int *saved_stdin, int *saved_stdout)
{
    *saved_stdin = -1;
    *saved_stdout = -1;

    if (command->input_file != NULL) {
        int fd = open_for_input(command->input_file);
        if (fd < 0) {
            return -1;
        }
        *saved_stdin = dup(STDIN_FILENO);
        if (*saved_stdin < 0 || dup2(fd, STDIN_FILENO) < 0) {
            perror("dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }

    if (command->output_file != NULL) {
        int fd = open_for_output(command->output_file, command->append);
        if (fd < 0) {
            if (*saved_stdin >= 0) {
                dup2(*saved_stdin, STDIN_FILENO);
                close(*saved_stdin);
                *saved_stdin = -1;
            }
            return -1;
        }
        *saved_stdout = dup(STDOUT_FILENO);
        if (*saved_stdout < 0 || dup2(fd, STDOUT_FILENO) < 0) {
            perror("dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }
    return 0;
}

static void restore_builtin_stdio(int saved_stdin, int saved_stdout)
{
    if (saved_stdin >= 0) {
        (void)dup2(saved_stdin, STDIN_FILENO);
        close(saved_stdin);
    }
    if (saved_stdout >= 0) {
        (void)dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdout);
    }
}

static int builtin_cd(const Command *command)
{
    const char *destination;

    if (command->argc > 2) {
        fprintf(stderr, "cd: too many arguments\n");
        return -1;
    }
    destination = command->argc == 2 ? command->argv[1] : getenv("HOME");
    if (destination == NULL) {
        fprintf(stderr, "cd: HOME is not set\n");
        return -1;
    }
    if (chdir(destination) < 0) {
        fprintf(stderr, "cd: %s: %s\n", destination, strerror(errno));
        return -1;
    }
    return 0;
}

static int builtin_pwd(const Command *command)
{
    char cwd[PATH_MAX];

    if (command->argc > 1) {
        fprintf(stderr, "pwd: too many arguments\n");
        return -1;
    }
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("pwd");
        return -1;
    }
    puts(cwd);
    return 0;
}

static int builtin_history(const Command *command, const ShellState *state)
{
    size_t i;

    if (command->argc > 1) {
        fprintf(stderr, "history: too many arguments\n");
        return -1;
    }
    for (i = 0; i < state->history_count; i++) {
        printf("%zu  %s\n", i + 1, state->history[i]);
    }
    return 0;
}

static int builtin_exit(const Command *command, ShellState *state)
{
    char *end = NULL;
    long code = 0;

    if (command->argc > 2) {
        fprintf(stderr, "exit: too many arguments\n");
        return -1;
    }
    if (command->argc == 2) {
        errno = 0;
        code = strtol(command->argv[1], &end, 10);
        if (errno != 0 || end == command->argv[1] || *end != '\0' || code < 0 || code > 255) {
            fprintf(stderr, "exit: status must be an integer from 0 to 255\n");
            return -1;
        }
    }
    state->should_exit = (int)code + 1;
    return 0;
}

int handle_builtin(const Command *command, ShellState *state, JobTable *jobs)
{
    int saved_stdin;
    int saved_stdout;
    const char *name;

    if (command == NULL || command->argc == 0 || !is_builtin_name(command->argv[0])) {
        return 0;
    }

    if (redirect_builtin_stdio(command, &saved_stdin, &saved_stdout) < 0) {
        return 1;
    }

    name = command->argv[0];
    if (strcmp(name, "cd") == 0) {
        (void)builtin_cd(command);
    } else if (strcmp(name, "pwd") == 0) {
        (void)builtin_pwd(command);
    } else if (strcmp(name, "history") == 0) {
        (void)builtin_history(command, state);
    } else if (strcmp(name, "jobs") == 0) {
        if (command->argc > 1) {
            fprintf(stderr, "jobs: too many arguments\n");
            /* Keep the command handled after reporting the usage error. */
        } else {
            jobs_reap(jobs);
            jobs_print(jobs);
            jobs_remove_completed(jobs);
        }
    } else if (strcmp(name, "exit") == 0) {
        (void)builtin_exit(command, state);
    }

    restore_builtin_stdio(saved_stdin, saved_stdout);
    return 1;
}
