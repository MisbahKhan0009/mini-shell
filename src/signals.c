#include "signals.h"

#include <signal.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t child_signal_pending = 0;

static void handle_sigint(int signal_number)
{
    (void)signal_number;
    /* Keep the shell alive; the foreground child has the default handler. */
    write(STDOUT_FILENO, "\n", 1);
}

static void handle_sigchld(int signal_number)
{
    (void)signal_number;
    child_signal_pending = 1;
}

void install_signal_handlers(void)
{
    struct sigaction action;

    memset(&action, 0, sizeof(action));
    sigemptyset(&action.sa_mask);
    action.sa_handler = handle_sigint;
    action.sa_flags = SA_RESTART;
    sigaction(SIGINT, &action, NULL);

    memset(&action, 0, sizeof(action));
    sigemptyset(&action.sa_mask);
    action.sa_handler = handle_sigchld;
    action.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &action, NULL);

    signal(SIGQUIT, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);
}

int sigchld_pending(void)
{
    return child_signal_pending != 0;
}

void clear_sigchld_pending(void)
{
    child_signal_pending = 0;
}
