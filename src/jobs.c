#include "jobs.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

void jobs_init(JobTable *table)
{
    memset(table, 0, sizeof(*table));
    table->next_id = 1;
}

int jobs_add(JobTable *table, const pid_t *pids, int pid_count, const char *command)
{
    Job *job;

    if (table->count >= MAX_JOBS || pid_count <= 0 || pid_count > MAX_COMMANDS) {
        fprintf(stderr, "myshell: cannot track more background jobs\n");
        return -1;
    }

    job = &table->jobs[table->count++];
    memset(job, 0, sizeof(*job));
    job->id = table->next_id++;
    job->pid_count = pid_count;
    memcpy(job->pids, pids, (size_t)pid_count * sizeof(pid_t));
    snprintf(job->command, sizeof(job->command), "%s", command != NULL ? command : "");
    printf("[%d] %d\n", job->id, (int)job->pids[0]);
    return job->id;
}

void jobs_reap(JobTable *table)
{
    int i;
    int j;

    for (i = 0; i < table->count; i++) {
        Job *job = &table->jobs[i];
        for (j = 0; j < job->pid_count; j++) {
            int status;
            pid_t result;

            if (job->completed[j]) {
                continue;
            }
            do {
                result = waitpid(job->pids[j], &status, WNOHANG);
            } while (result < 0 && errno == EINTR);

            if (result == job->pids[j] || (result < 0 && errno == ECHILD)) {
                job->completed[j] = 1;
            }
        }
    }
}

void jobs_print(const JobTable *table)
{
    int i;
    int j;

    for (i = 0; i < table->count; i++) {
        const Job *job = &table->jobs[i];
        int complete = 1;
        for (j = 0; j < job->pid_count; j++) {
            if (!job->completed[j]) {
                complete = 0;
                break;
            }
        }
        printf("[%d] %s\t%s\n", job->id, complete ? "Done" : "Running", job->command);
    }
}

void jobs_remove_completed(JobTable *table)
{
    int read_index;
    int write_index = 0;

    for (read_index = 0; read_index < table->count; read_index++) {
        Job *job = &table->jobs[read_index];
        int complete = 1;
        int j;

        for (j = 0; j < job->pid_count; j++) {
            if (!job->completed[j]) {
                complete = 0;
                break;
            }
        }
        if (!complete) {
            if (write_index != read_index) {
                table->jobs[write_index] = *job;
            }
            write_index++;
        }
    }
    table->count = write_index;
}

void jobs_terminate_all(JobTable *table)
{
    int i;
    int j;

    for (i = 0; i < table->count; i++) {
        Job *job = &table->jobs[i];
        for (j = 0; j < job->pid_count; j++) {
            if (!job->completed[j]) {
                (void)kill(job->pids[j], SIGTERM);
            }
        }
    }
    for (i = 0; i < table->count; i++) {
        Job *job = &table->jobs[i];
        for (j = 0; j < job->pid_count; j++) {
            if (!job->completed[j]) {
                while (waitpid(job->pids[j], NULL, 0) < 0 && errno == EINTR) {
                    /* Retry if a non-fatal signal interrupted the wait. */
                }
            }
        }
    }
    table->count = 0;
}
