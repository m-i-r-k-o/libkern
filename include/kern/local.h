#ifndef KERN_LOCAL_H
#define KERN_LOCAL_H

#include <kern/job.h>

#define KERN_HANDLE_KEY
#define KERN_HANDLE_ONCE
#include <kern/handle.h>

#define KERN_LOCAL_INIT {{KERN_HANDLE_ONCE_INIT, {0}}}

typedef struct kern_local {
    kern_handle_once _once;
    kern_handle_key _key;
} kern_local[1];

void *kern_specific(kern_local local, kern_job init, kern_job relase);

#endif
