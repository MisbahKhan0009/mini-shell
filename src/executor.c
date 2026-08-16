#include "executor.h"

#include "jobs.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static void close_pipes(int pipes[MAX_COMMANDS - 1][2], int pipe_count)
{
    int i;
    for (i = 0; i < pipe_count; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}

static int redirect_input(const char *path)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror(path);
        return -1;
    }
    if (dup2(fd, STDIN_FILENO) < 0) {
        perror("dup2");
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

static int redirect_output(const char *path, int append)
{
    int flags = O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC);
    int fd = open(path, flags, 0644);
    if (fd < 0) {
        perror(path);
        return -1;
    }
    if (dup2(fd, STDOUT_FILENO) < 0) {
        perror("dup2");
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

static int apply_redirections(const Command *command)
{
    if (command->input_file != NULL && redirect_input(command->input_file) < 0) {
        return -1;
    }
    if (command->output_file != NULL && redirect_output(command->output_file, command->append) < 0) {
        return -1;
    }
    return 0;
}

static void reset_child_signals(void)
{
    signal(SIGINT, SIG_DFL);
    signal(SIGQUIT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);
    signal(SIGTTIN, SIG_DFL);
    signal(SIGTTOU, SIG_DFL);
    signal(SIGCHLD, SIG_DFL);
}

static void terminate_spawned(const pid_t *pids, int pid_count)
{
    int i;

    for (i = 0; i < pid_count; i++) {
        (void)kill(pids[i], SIGTERM);
    }
    for (i = 0; i < pid_count; i++) {
        while (waitpid(pids[i], NULL, 0) < 0 && errno == EINTR) {
            /* Keep waiting for every child. */
        }
    }
}

int execute_pipeline(const Pipeline *pipeline, const char *command_line, JobTable *jobs)
{
    int pipes[MAX_COMMANDS - 1][2];
    pid_t pids[MAX_COMMANDS];
    int pipe_count = pipeline->command_count - 1;
    int spawned = 0;
    int i;

    for (i = 0; i < pipe_count; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe");
            close_pipes(pipes, i);
            return -1;
        }
    }

    for (i = 0; i < pipeline->command_count; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            close_pipes(pipes, pipe_count);
            terminate_spawned(pids, spawned);
            return -1;
        }
        if (pid == 0) {
            if (i > 0 && dup2(pipes[i - 1][0], STDIN_FILENO) < 0) {
                perror("dup2");
                _exit(126);
            }
            if (i < pipe_count && dup2(pipes[i][1], STDOUT_FILENO) < 0) {
                perror("dup2");
                _exit(126);
            }
            close_pipes(pipes, pipe_count);
            reset_child_signals();

            if (apply_redirections(&pipeline->commands[i]) < 0) {
                _exit(126);
            }
            execvp(pipeline->commands[i].argv[0], pipeline->commands[i].argv);
            fprintf(stderr, "myshell: %s: %s\n", pipeline->commands[i].argv[0], strerror(errno));
            _exit(errno == ENOENT ? 127 : 126);
        }
        pids[spawned++] = pid;
    }

    close_pipes(pipes, pipe_count);

    if (pipeline->background) {
        if (jobs_add(jobs, pids, spawned, command_line) < 0) {
            terminate_spawned(pids, spawned);
            return -1;
        }
        return 0;
    }

    for (i = 0; i < spawned; i++) {
        int status;
        while (waitpid(pids[i], &status, 0) < 0) {
            if (errno != EINTR) {
                perror("waitpid");
                break;
            }
        }
    }
    return 0;
}
