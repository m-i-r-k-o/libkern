#include "kern/thread.h"

#define KERN_HANDLE_LOCK
#define KERN_HANDLE_KEY
#define KERN_HANDLE_ONCE
#define KERN_HANDLE_THREAD
#include "kern/handle.h"

#include <stdlib.h>

struct kern_thread {
    kern_handle_thread handle;
    kern_job job;
    void *arg;
};

struct kern_threads {
    kern_handle_thread *threads;
    size_t count;
    kern_handle_event event;
    kern_handle_lock lock;
    kern_job job;
    void *arg;
};

typedef struct {
    kern_threads *team;
    size_t id;
    int err;
} thread_info;

static kern_handle_thread_ret KERN_HANDLE_THREAD_FN thread_runner(void *ptr) {
    kern_thread *thread = ptr;
    thread->job(thread->arg);
    return KERN_HANDLE_THREAD_EXIT;
}

kern_thread *kern_throutine(kern_job job, void *arg) {
    if(!job) {
        kernerr = KERN_INVALID_ARG;
        return NULL;
    }

    kern_thread *thread = malloc(sizeof(kern_thread));
    if(!thread) {
        kernerr = KERN_OUT_OF_MEMORY;
        return NULL;
    }

    thread->job = job;
    thread->arg = arg;

    int err = kern_handle_thread_create(&thread->handle, thread_runner, thread);
    if(err) {
        kernerr = err;
        return NULL;
    }

    return thread;
}

void kern_join(kern_thread *thread) {
    kern_handle_thread_join(&thread->handle);
    free(thread);
}

/**
 * @brief Chiave TLS (Thread-Local Storage) personale per ogni thread contenente le sue informazioni
 */
static kern_handle_key thread_info_key;

static void init_thread_info(void *arg) {
    int *err = arg;
    *err = kern_handle_key_init(&thread_info_key, free);
}

static kern_handle_thread_ret KERN_HANDLE_THREAD_FN team_runner(void *ptr) {
    thread_info *args = ptr;

    thread_info *info = kern_handle_key_getspecific(&thread_info_key);
    if(!info) {
        info = malloc(sizeof(thread_info));
        if(!info) {
            args->err = KERN_OUT_OF_MEMORY;
            return KERN_HANDLE_THREAD_EXIT;
        }
    }

    *info = *args;
    free(args);

    kern_handle_key_setspecific(&thread_info_key, info);
    info->team->job(info->team->arg);

    return KERN_HANDLE_THREAD_EXIT;
}

kern_threads *kern_parallel(size_t count, kern_job job, void *arg) {
    static kern_handle_once id_once = KERN_HANDLE_ONCE_INIT;

    if(count == 0 || !job) {
        kernerr = KERN_INVALID_ARG;
        return NULL;
    }

    int init_err = KERN_OK;
    int once_err = kern_handle_once_execute(&id_once, init_thread_info, &init_err);

    if(once_err) kernerr = once_err;
    if(init_err) kernerr = init_err;
    if(init_err || once_err) return NULL;

    kern_threads *team = malloc(sizeof(kern_threads));
    if(!team) {
        kernerr = KERN_OUT_OF_MEMORY;
        return NULL;
    }

    team->threads = malloc(count * sizeof(kern_handle_thread));
    if(!team->threads) {
        kernerr = KERN_OUT_OF_MEMORY;
        free(team);
        return NULL;
    }

    team->count = count;

    int event_err = kern_handle_event_init(&team->event);
    if(event_err) {
        kernerr = event_err;
        free(team->threads);
        free(team);
        return NULL;
    }

    int lock_err = kern_handle_lock_init(&team->lock);
    if(lock_err) {
        kernerr = lock_err;
        kern_handle_event_destroy(&team->event);
        free(team->threads);
        free(team);
        return NULL;
    }

    team->job = job;
    team->arg = arg;

    size_t num = 0;

    while(num < count) {
        thread_info *args = malloc(sizeof(thread_info));
        if(!args) {
            kernerr = KERN_OUT_OF_MEMORY;
            break;
        }

        args->team = team;
        args->id = num;

        int thread_err = kern_handle_thread_create(&team->threads[num], team_runner, args);
        if(thread_err) {
            kernerr = thread_err;
            break;
        }

        num++;
    }

    if(num < count) {
        for(size_t n = 0; n < num; n++) {
            kern_handle_thread_join(&team->threads[n]);
        }
    }

    return team;
}

void kern_syncronize(kern_threads *team) {
    if(!team) {
        kernerr = KERN_INVALID_ARG;
        return;
    }

    for(size_t n = 0; n < team->count; n++) {
        kern_handle_thread_join(&team->threads[n]);
    }

    kern_handle_lock_destroy(&team->lock);
    kern_handle_event_destroy(&team->event);

    free(team->threads);
    free(team);
}

size_t kern_threadnum(void) {
    thread_info *info = kern_handle_key_getspecific(&thread_info_key);
    if(!info) return 0;
    return info->id;
}

void kern_wait(void) {
    thread_info *info = kern_handle_key_getspecific(&thread_info_key);
    if(!info) {
        kernerr = KERN_USELESS_WAIT;
        return;
    }

    kern_handle_event_wait(&info->team->event, &info->team->lock);
}

void kern_exit(void) {
    kern_handle_thread_exit();
}
