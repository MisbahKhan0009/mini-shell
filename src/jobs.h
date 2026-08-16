#ifndef MYSHELL_JOBS_H
#define MYSHELL_JOBS_H

#include "shell.h"

void jobs_init(JobTable *table);
int jobs_add(JobTable *table, const pid_t *pids, int pid_count, const char *command);
void jobs_reap(JobTable *table);
void jobs_print(const JobTable *table);
void jobs_remove_completed(JobTable *table);
void jobs_terminate_all(JobTable *table);

#endif
