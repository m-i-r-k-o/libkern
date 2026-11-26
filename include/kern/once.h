#ifndef KERN_ONCE_H
#define KERN_ONCE_H

#include <kern/job.h>

#define KERN_HANDLE_ONCE
#include <kern/handle.h>

#define KERN_ONCE_INIT {{KERN_HANDLE_ONCE_INIT}}

typedef struct {
    kern_handle_once _handle;
} kern_once[1];

int kern_onlyonce(kern_once once, kern_job job, void *arg);

#endif
