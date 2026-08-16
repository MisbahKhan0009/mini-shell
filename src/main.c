#include "builtins.h"
#include "executor.h"
#include "jobs.h"
#include "parser.h"
#include "signals.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void add_history(ShellState *state, const char *line)
{
    size_t length;

    if (line == NULL || line[0] == '\0') {
        return;
    }
    if (state->history_count == MAX_HISTORY) {
        memmove(state->history, state->history + 1,
                (MAX_HISTORY - 1) * sizeof(state->history[0]));
        state->history_count--;
    }
    length = strlen(line);
    if (length >= MAX_LINE) {
        length = MAX_LINE - 1;
    }
    memcpy(state->history[state->history_count], line, length);
    state->history[state->history_count][length] = '\0';
    state->history_count++;
}

static int read_command_line(char *line, size_t line_size)
{
    size_t length;
    int character;

    if (fgets(line, line_size, stdin) == NULL) {
        return 0;
    }
    length = strlen(line);
    if (length > 0 && line[length - 1] == '\n') {
        line[length - 1] = '\0';
        return 1;
    }
    if (!feof(stdin)) {
        while ((character = getchar()) != '\n' && character != EOF) {
            /* Discard the remainder of an overlong command line. */
        }
        fprintf(stderr, "myshell: command line is too long (maximum %d characters)\n", MAX_LINE - 1);
    }
    return 1;
}

static void print_prompt(void)
{
    fputs("myshell> ", stdout);
    fflush(stdout);
}

int main(void)
{
    ShellState state = {0};
    JobTable jobs;
    char line[MAX_LINE];
    char parse_error[128];

    setvbuf(stdout, NULL, _IOLBF, 0);
    jobs_init(&jobs);
    install_signal_handlers();

    while (!state.should_exit) {
        Pipeline pipeline;

        if (sigchld_pending()) {
            jobs_reap(&jobs);
            clear_sigchld_pending();
        }
        jobs_reap(&jobs);

        if (isatty(STDIN_FILENO)) {
            print_prompt();
        }
        if (!read_command_line(line, sizeof(line))) {
            if (isatty(STDIN_FILENO)) {
                putchar('\n');
            }
            break;
        }
        if (line[0] == '\0') {
            continue;
        }

        add_history(&state, line);
        if (parse_line(line, &pipeline, parse_error, sizeof(parse_error)) < 0) {
            fprintf(stderr, "myshell: parse error: %s\n", parse_error);
            continue;
        }

        if (pipeline.command_count == 1 && !pipeline.background &&
            handle_builtin(&pipeline.commands[0], &state, &jobs)) {
            free_pipeline(&pipeline);
            continue;
        }
        (void)execute_pipeline(&pipeline, line, &jobs);
        free_pipeline(&pipeline);
    }

    jobs_reap(&jobs);
    jobs_terminate_all(&jobs);
    return 0;
}
