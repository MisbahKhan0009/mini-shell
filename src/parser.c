#include "parser.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    TOKEN_WORD,
    TOKEN_PIPE,
    TOKEN_INPUT,
    TOKEN_OUTPUT,
    TOKEN_APPEND,
    TOKEN_BACKGROUND,
    TOKEN_END,
    TOKEN_ERROR
} TokenType;

static void set_error(char *error, size_t error_size, const char *message)
{
    if (error != NULL && error_size > 0) {
        snprintf(error, error_size, "%s", message);
    }
}

static TokenType next_token(char **cursor, char **value, char *error, size_t error_size)
{
    char buffer[MAX_LINE];
    char *read = *cursor;
    size_t length = 0;
    int quote = 0;

    while (isspace((unsigned char)*read)) {
        read++;
    }
    *cursor = read;

    if (*read == '\0') {
        return TOKEN_END;
    }
    if (*read == '|') {
        *cursor = read + 1;
        return TOKEN_PIPE;
    }
    if (*read == '<') {
        *cursor = read + 1;
        return TOKEN_INPUT;
    }
    if (*read == '>') {
        if (read[1] == '>') {
            *cursor = read + 2;
            return TOKEN_APPEND;
        }
        *cursor = read + 1;
        return TOKEN_OUTPUT;
    }
    if (*read == '&') {
        *cursor = read + 1;
        return TOKEN_BACKGROUND;
    }

    while (*read != '\0') {
        if (quote == 0 && isspace((unsigned char)*read)) {
            break;
        }
        if (quote == 0 && (*read == '|' || *read == '<' || *read == '>' || *read == '&')) {
            break;
        }
        if (*read == '\\' && quote != '\'') {
            read++;
            if (*read == '\0') {
                set_error(error, error_size, "unfinished escape sequence");
                return TOKEN_ERROR;
            }
            if (length >= sizeof(buffer) - 1) {
                set_error(error, error_size, "token is too long");
                return TOKEN_ERROR;
            }
            buffer[length++] = *read++;
            continue;
        }
        if (*read == '\'' || *read == '"') {
            if (quote == 0) {
                quote = *read++;
                continue;
            }
            if (quote == *read) {
                quote = 0;
                read++;
                continue;
            }
        }
        if (length >= sizeof(buffer) - 1) {
            set_error(error, error_size, "token is too long");
            return TOKEN_ERROR;
        }
        buffer[length++] = *read++;
    }

    if (quote != 0) {
        set_error(error, error_size, "unterminated quote");
        return TOKEN_ERROR;
    }
    buffer[length] = '\0';
    *value = strdup(buffer);
    if (*value == NULL) {
        set_error(error, error_size, "out of memory");
        return TOKEN_ERROR;
    }
    *cursor = read;
    return TOKEN_WORD;
}

int parse_line(char *line, Pipeline *pipeline, char *error, size_t error_size)
{
    char *cursor = line;
    char *value = NULL;
    TokenType token;
    Command *command;

    memset(pipeline, 0, sizeof(*pipeline));
    if (error != NULL && error_size > 0) {
        error[0] = '\0';
    }

    pipeline->command_count = 1;
    command = &pipeline->commands[0];

    for (;;) {
        token = next_token(&cursor, &value, error, error_size);
        if (token == TOKEN_ERROR) {
            free_pipeline(pipeline);
            return -1;
        }
        if (token == TOKEN_END) {
            break;
        }

        if (token == TOKEN_WORD) {
            if (command->argc >= MAX_ARGS - 1) {
                free(value);
                set_error(error, error_size, "too many arguments");
                free_pipeline(pipeline);
                return -1;
            }
            command->argv[command->argc++] = value;
            value = NULL;
            continue;
        }

        if (token == TOKEN_PIPE) {
            if (command->argc == 0) {
                set_error(error, error_size, "pipe requires a command before it");
                free_pipeline(pipeline);
                return -1;
            }
            if (pipeline->command_count >= MAX_COMMANDS) {
                set_error(error, error_size, "too many commands in pipeline");
                free_pipeline(pipeline);
                return -1;
            }
            command->argv[command->argc] = NULL;
            command = &pipeline->commands[pipeline->command_count++];
            continue;
        }

        if (token == TOKEN_INPUT || token == TOKEN_OUTPUT || token == TOKEN_APPEND) {
            char **target;

            if (token == TOKEN_INPUT) {
                target = &command->input_file;
            } else {
                target = &command->output_file;
                command->append = (token == TOKEN_APPEND);
            }
            if (*target != NULL) {
                set_error(error, error_size, "duplicate redirection");
                free_pipeline(pipeline);
                return -1;
            }
            token = next_token(&cursor, &value, error, error_size);
            if (token != TOKEN_WORD || value[0] == '\0') {
                if (token == TOKEN_WORD) {
                    free(value);
                    value = NULL;
                }
                set_error(error, error_size, "redirection requires a filename");
                free_pipeline(pipeline);
                return -1;
            }
            *target = value;
            value = NULL;
            continue;
        }

        if (token == TOKEN_BACKGROUND) {
            token = next_token(&cursor, &value, error, error_size);
            if (command->argc == 0) {
                if (token == TOKEN_WORD) {
                    free(value);
                    value = NULL;
                }
                set_error(error, error_size, "background operator requires a command");
                free_pipeline(pipeline);
                return -1;
            }
            if (token != TOKEN_END) {
                if (token == TOKEN_WORD) {
                    free(value);
                    value = NULL;
                }
                set_error(error, error_size, "background operator must be at the end");
                free_pipeline(pipeline);
                return -1;
            }
            pipeline->background = 1;
            break;
        }
    }

    if (command->argc == 0) {
        set_error(error, error_size, "expected a command");
        free_pipeline(pipeline);
        return -1;
    }
    command->argv[command->argc] = NULL;
    return 0;
}

void free_pipeline(Pipeline *pipeline)
{
    int i;
    int j;

    if (pipeline == NULL) {
        return;
    }
    for (i = 0; i < pipeline->command_count && i < MAX_COMMANDS; i++) {
        Command *command = &pipeline->commands[i];
        for (j = 0; j < command->argc && j < MAX_ARGS; j++) {
            free(command->argv[j]);
            command->argv[j] = NULL;
        }
        free(command->input_file);
        free(command->output_file);
        command->input_file = NULL;
        command->output_file = NULL;
    }
}
