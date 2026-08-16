#ifndef MYSHELL_EXECUTOR_H
#define MYSHELL_EXECUTOR_H

#include "shell.h"

int execute_pipeline(const Pipeline *pipeline, const char *command_line, JobTable *jobs);

#endif
