# myshell

`myshell` is a standalone Linux command-line shell written in C. It does not invoke Bash, Zsh, or another shell to interpret commands. Instead, it reads and parses input itself, creates processes with `fork()`, replaces child processes with programs through `execvp()`, connects pipelines with `pipe()` and `dup2()`, and waits for foreground children with `waitpid()`.

The project is intentionally modular so that each operating-system concept can be inspected independently during a demonstration or viva.

## Features

| Area | Supported behavior |
|---|---|
| Prompt and loop | Interactive `myshell> ` prompt, EOF handling, and repeated command execution |
| Execution | Any executable available on `$PATH`, including arguments and quoted values |
| Built-ins | `cd`, `pwd`, `history`, `jobs`, and `exit` run in the shell process |
| Redirection | `<` input, `>` overwrite output, and `>>` append output |
| Pipelines | N-stage pipelines such as `cat file | grep text | wc -l` |
| Background work | `command &` launches without blocking the prompt |
| Signals | The shell survives `Ctrl+C`; foreground children restore default signal behavior |
| Zombie prevention | `SIGCHLD` marks pending child activity and the main loop reaps jobs with `waitpid(..., WNOHANG)` |
| Validation | Malformed operators, unterminated quotes, excessive arguments, and missing files produce errors rather than crashes |

## Build and run

A POSIX Linux system with GCC and GNU Make is required. From the project root, run:

```bash
make
./bin/myshell
```

The executable is a real ELF binary. Once it starts, commands are interpreted by `myshell` itself. The `make run` target is also available.

## Examples

```text
myshell> pwd
myshell> cd /tmp
myshell> echo hello > output.txt
myshell> cat < output.txt | tr a-z A-Z
HELLO
myshell> sleep 10 &
[1] 12345
myshell> jobs
[1] Running        sleep 10
myshell> history
```

Use `Ctrl+C` during a foreground command such as `sleep 10` to interrupt the child while leaving the shell available for another command. Use `exit` or press `Ctrl+D` to leave the shell.

## Project layout

| Path | Responsibility |
|---|---|
| `src/main.c` | Interactive loop, prompt, history capture, and dispatch |
| `src/parser.c` | Tokenization, quote removal, operator recognition, and validation |
| `src/executor.c` | `fork`, `execvp`, pipes, redirection, and foreground/background execution |
| `src/builtins.c` | Shell-process built-ins and temporary standard-descriptor redirection |
| `src/signals.c` | `SIGINT` and `SIGCHLD` policy for the interactive shell |
| `src/jobs.c` | Background process table and non-blocking reaping |
| `include/shell.h` | Shared structures and limits |
| `tests/test_commands.sh` | Automated command-level regression tests |
| `REPORT.md` | Operating-systems theory mapping for submission and viva preparation |

## Testing

Run the automated test suite with:

```bash
make test
```

The tests cover normal external commands, directory changes, output overwrite and append modes, input redirection, pipelines, background jobs, history, invalid commands, and malformed pipelines. Build artifacts are placed in `obj/` and `bin/`, both of which are ignored by Git.

## Design notes and limitations

The parser supports shell-like single and double quotes and backslash escaping, but this is not a scripting language. It deliberately does not implement variables, command substitution, conditionals, loops, glob expansion, or full Bash compatibility. Basic listing of background jobs is included as a stretch feature; suspension-oriented `fg` and `bg` semantics and terminal process-group management are outside the current scope.

The shell keeps a bounded in-memory history of 100 commands. It also bounds a command line at 1023 characters, an argument vector at 63 arguments, a pipeline at 16 commands, and the background table at 64 jobs. These limits make allocation and error handling explicit for a course project.
