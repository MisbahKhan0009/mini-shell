#ifndef MYSHELL_BUILTINS_H
#define MYSHELL_BUILTINS_H

#include "shell.h"

int handle_builtin(const Command *command, ShellState *state, JobTable *jobs);

#endif
