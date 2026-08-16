#ifndef MYSHELL_PARSER_H
#define MYSHELL_PARSER_H

#include "shell.h"

int parse_line(char *line, Pipeline *pipeline, char *error, size_t error_size);
void free_pipeline(Pipeline *pipeline);

#endif
