#ifndef KERN_THREAD_H
#define KERN_THREAD_H

#include <stddef.h>
#include <kern/job.h>

typedef struct kern_thread kern_thread;

typedef struct kern_threads kern_threads;

kern_thread *kern_throutine(kern_job job, void *arg);

void kern_join(kern_thread *thread);

kern_threads *kern_parallel(size_t count, kern_job job, void *arg);

void kern_syncronize(kern_threads *team);

size_t kern_threadnum(void);

void kern_wait(void);

void kern_exit(void);

#endif
