#include "kern/unit.h"
#include "kern/job.h"
#include "kern/thread.h"
#include "private.h"

#define KERN_HANDLE_LOCK
#define KERN_HANDLE_ONCE
#include "kern/handle.h"

#include <stddef.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <unistd.h>
#endif

typedef struct {
    kern_threads *threads;
    size_t count;
    job_queue queue;
    kern_handle_event event;
    kern_handle_lock lock;
    size_t active_tasks;
} thread_unit;

static thread_unit thread_pool = {0};

static void count_cores(void *arg) {
    size_t *count = arg;
#ifdef _WIN32
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    *count = (size_t)(info.dwNumberOfProcessors);
#else
    long cores = sysconf(_SC_NPROCESSORS_ONLN);
    if(cores <= 0) cores = 1;
    *count = (size_t)(cores);
#endif
}

static void accept_request(void *arg) {
    (void)arg;

    while(1) {
        queue_item item;

        kern_handle_lock_enter(&thread_pool.lock);

        while(job_queue_length(&thread_pool.queue) == 0) {
            kern_handle_event_wait(&thread_pool.event, &thread_pool.lock);
        }

        queue_get_job(&item, &thread_pool.queue);

        if(item.job != accept_request) thread_pool.active_tasks++;

        kern_handle_lock_leave(&thread_pool.lock);

        if(item.job == accept_request) break;
        item.job(item.arg);

        kern_handle_lock_enter(&thread_pool.lock);

        thread_pool.active_tasks--;

        if(job_queue_length(&thread_pool.queue) == 0 && thread_pool.active_tasks == 0) {
            kern_handle_event_broadcast(&thread_pool.event, thread_pool.count);
        }

        kern_handle_lock_leave(&thread_pool.lock);
    }
}

size_t kern_cores(void) {
    static kern_handle_once once = KERN_HANDLE_ONCE_INIT;
    static size_t cores = 0;

    int err = kern_handle_once_execute(&once, count_cores, &cores);
    if(err) {
        kernerr = err;
        return 0;
    }

    return cores;
}

void kern_setup(size_t num) {
    if(thread_pool.threads || num == 0) return;

    thread_pool.count = num;

    int lock_err = kern_handle_lock_init(&thread_pool.lock);
    if(lock_err) {
        kernerr = lock_err;
        return;
    }

    int event_err = kern_handle_event_init(&thread_pool.event);
    if(event_err) {
        kernerr = event_err;
        kern_handle_lock_destroy(&thread_pool.lock);
        return;
    }

    job_queue_init(&thread_pool.queue);

    thread_pool.threads = kern_parallel(num, accept_request, NULL);

    if(!thread_pool.threads) {
        job_queue_delete(&thread_pool.queue);
        kern_handle_event_destroy(&thread_pool.event);
        kern_handle_lock_destroy(&thread_pool.lock);
    }
}

void kern_close(void) {
    if(!thread_pool.threads) return;

    kern_handle_lock_enter(&thread_pool.lock);

    for(size_t n = 0; n < thread_pool.count; n++) {
        queue_item item = {accept_request, NULL};
        int err = queue_put_job(&thread_pool.queue, &item);

        if(err) {
            kernerr = err;
            kern_handle_lock_leave(&thread_pool.lock);
            return;
        }
    }

    kern_handle_event_broadcast(&thread_pool.event, thread_pool.count);
    kern_handle_lock_leave(&thread_pool.lock);

    thread_pool.threads = NULL;
}

void kern_request(kern_job job, void *arg) {
    if(!job) {
        kernerr = KERN_INVALID_ARG;
        return;
    }

    if(!thread_pool.threads) {
        atexit(kern_close);
        kern_setup(KERN_CPU);
    }

    if(!thread_pool.threads) return;

    queue_item item = {job, arg};

    kern_handle_lock_enter(&thread_pool.lock);

    int err = queue_put_job(&thread_pool.queue, &item);
    if(err) {
        kernerr = err;
        kern_handle_lock_leave(&thread_pool.lock);
        return;
    }

    kern_handle_event_signal(&thread_pool.event);

    while(job_queue_length(&thread_pool.queue) > 0 || thread_pool.active_tasks > 0) {
        kern_handle_event_wait(&thread_pool.event, &thread_pool.lock);
    }

    kern_handle_lock_leave(&thread_pool.lock);
}

void kern_barrier(void) {
    if(!thread_pool.threads) return;

    kern_handle_lock_enter(&thread_pool.lock);

    while(job_queue_length(&thread_pool.queue) > 0 || thread_pool.active_tasks > 0) {
        kern_handle_event_wait(&thread_pool.event, &thread_pool.lock);
    }

    kern_handle_lock_leave(&thread_pool.lock);
}
