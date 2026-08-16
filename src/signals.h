#ifndef MYSHELL_SIGNALS_H
#define MYSHELL_SIGNALS_H

void install_signal_handlers(void);
int sigchld_pending(void);
void clear_sigchld_pending(void);

#endif
