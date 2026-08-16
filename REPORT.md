# myshell: Operating Systems Theory Mapping

## 1. Introduction

This project implements a small Unix-like command-line shell as a standalone Linux executable. The shell is intentionally built around native POSIX process and file-descriptor interfaces rather than delegating command interpretation to another shell. Its architecture exposes the lifecycle of a process from creation through program replacement and termination, while also demonstrating inter-process communication, descriptor duplication, and asynchronous child notification.

The main loop reads one line, records it in bounded history, parses it into a pipeline structure, dispatches shell-owned built-ins directly, and sends external commands to the executor. The executor creates the required pipes, forks one child per pipeline stage, applies redirections, and calls `execvp()`. The parent closes its copies of the pipe descriptors and either waits for foreground children or records background children in the job table.

## 2. Feature-to-theory mapping

| Implementation feature | Main system calls or APIs | Operating-systems concept demonstrated |
|---|---|---|
| External command execution | `fork()`, `execvp()`, `waitpid()` | Process creation, program image replacement, and process lifecycle synchronization |
| `cd` built-in | `chdir()` | A directory change must happen in the shell process; a child-only change would disappear when the child exits |
| `pwd` built-in | `getcwd()` | Process working-directory state and system-provided pathname resolution |
| Input redirection | `open()`, `dup2()`, `close()` | File descriptors are per-process handles; standard input can be rebound before `exec()` |
| Output redirection | `open()` with `O_TRUNC` or `O_APPEND`, `dup2()` | Persistent file creation and replacement of standard output |
| Pipelines | `pipe()`, `fork()`, `dup2()` | Anonymous-kernel-buffer IPC between related processes |
| Background execution | `fork()` without immediate blocking wait | Concurrency and prompt responsiveness |
| Zombie prevention | `SIGCHLD`, `waitpid(..., WNOHANG)` | Parent responsibility for collecting terminated child status without blocking |
| `Ctrl+C` behavior | `sigaction()`, `signal()` | Different signal policies for the shell and the foreground child |
| Job table | `pid_t` arrays and completion flags | Tracking multiple related processes as one user-visible job |

The key descriptor rule is that `dup2()` is performed in a child before `execvp()`. The new program inherits the child’s descriptor table as part of the process image transition, so the executed program can use ordinary file descriptors 0 and 1 without knowing that the shell performed a redirection or pipeline connection.

## 3. Process and pipeline lifecycle

For a single external command, the parent calls `fork()`. The child resets interactive signals, applies any requested redirection, and calls `execvp()`. If `execvp()` fails, the child writes an error and exits with a failure status. The parent closes no-longer-needed descriptors and calls `waitpid()` for foreground execution.

For a pipeline, the parent creates one pipe between every pair of adjacent commands and forks one child per stage. Stage `i` maps the previous pipe’s read end to standard input and the next pipe’s write end to standard output. Every child then closes all inherited pipe descriptors so that EOF can propagate correctly. After all forks, the parent closes its copies. This close discipline is essential: an open write end held by the parent could keep a downstream reader waiting indefinitely.

Background pipelines use the same descriptor setup but do not immediately wait. Their process IDs are copied into the bounded job table. A `SIGCHLD` handler records that child activity occurred; the main loop then calls non-blocking `waitpid()` to collect completed children without performing unsafe complex work inside the signal handler.

## 4. Built-ins and shell state

External commands can be executed in children because their process-local effects are intended to end with the command. `cd` is different: the current working directory belongs to the shell process. Therefore, `cd` is recognized before the executor and calls `chdir()` directly in the parent. The same shell-process rule is used for `exit`, `history`, `pwd`, and `jobs`, allowing them to inspect or modify shell state.

Built-in redirection is implemented by temporarily saving standard descriptors with `dup()`, applying the requested `dup2()` mapping, running the built-in, and restoring the descriptors. This keeps a command such as `pwd > directory.txt` from permanently redirecting the shell’s own prompt.

## 5. Robustness and verification

The parser rejects unterminated quotes, unfinished escapes, missing redirection filenames, duplicate redirections, empty pipeline stages, misplaced background operators, excessive arguments, and excessive pipeline length. The executor reports failed system calls and failed program lookup without terminating the shell. All dynamically allocated parser tokens are released by `free_pipeline()` on both successful dispatch and parse failure.

The automated suite in `tests/test_commands.sh` verifies directory changes, input and output redirection, append mode, a two-stage pipeline, background job listing, history, invalid commands, and malformed pipeline input. The project is built with warnings enabled through the root `Makefile`:

```bash
make
make test
```

## 6. Known limitations

This is a command executor rather than a complete scripting language. It does not implement variables, glob expansion, command substitution, conditional syntax, loops, terminal process groups, or full `fg`/`bg` suspension semantics. History is stored only in memory for the current session, and history navigation using the terminal’s up-arrow key is not included. These boundaries keep the core process, IPC, descriptor, and signal demonstrations clear and auditable.

## References

[1]: https://pubs.opengroup.org/onlinepubs/9699919799/functions/fork.html "POSIX fork() specification"

[2]: https://pubs.opengroup.org/onlinepubs/9699919799/functions/exec.html "POSIX exec family specification"

[3]: https://pubs.opengroup.org/onlinepubs/9699919799/functions/pipe.html "POSIX pipe() specification"

[4]: https://pubs.opengroup.org/onlinepubs/9699919799/functions/dup2.html "POSIX dup2() specification"

[5]: https://pubs.opengroup.org/onlinepubs/9699919799/functions/waitpid.html "POSIX waitpid() specification"
