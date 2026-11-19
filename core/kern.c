#include "kern/kern.h"

#include "kern/error.h"
#include "kern/handle.h"

#include "internal.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
    #include <unistd.h>
#endif

struct kern_once {
    kern_handle_once handle;
};

kern_once *kern_onlyonce(kern_once *once, kern_job job, void *arg) {
    if(!job) {
        kernerr = KERN_INVALID_ARG;
        return NULL;
    }

    if(once) return once;

    once = malloc(sizeof(kern_once));
    if(!once) {
        kernerr = KERN_OUT_OF_MEMORY;
        return NULL;
    }

    int err = kern_handle_once_execute(&once->handle, job, arg);
   
    if(err) {
        kernerr = err;
        free(once);
        return NULL;
    }

    err = atexit_track_pointer(once, free);
    if(err) {
        kernerr = err;
        free(once);
        return NULL;
    }

    return once;
}

struct kern_local {
    kern_handle_key key;
    kern_handle_once once;
    kern_job relase;
};

typedef struct {
    kern_local *local;
    int err;
} local_once_args;

typedef struct {
    kern_local *local;
    void *attr;
} local_specific;

static void KERN_HANDLE_KEY_FN local_free(void *ptr) {
    local_specific *ls = ptr;
    if(!ls) return;

    if(ls->local->relase) {
        kern_handle_key_setspecific(&ls->local->key, ls);
        ls->local->relase(ls->local);
        kern_handle_key_setspecific(&ls->local->key, NULL);
    }

    if(ls->attr) free(ls->attr);
    kern_handle_key_destroy(&ls->local->key);
    free(ls->local);
    free(ls);
}

static inline void local_init(void *ptr) {
    local_once_args *args = ptr;
    args->err = kern_handle_key_init(&args->local->key, local_free);
}

void *kern_specific(kern_local **localp, size_t size, kern_job init, kern_job relase) {
    if(!localp || size == 0) {
        kernerr = KERN_INVALID_ARG;
        return NULL;
    }

    if(!*localp) {
        *localp = malloc(sizeof(kern_local));
        if(!*localp) {
            kernerr = KERN_OUT_OF_MEMORY;
            return NULL;
        }

        (*localp)->relase = NULL;

        kern_handle_once_init(&(*localp)->once);
    }

    kern_local *local = *localp;

    local_once_args args = {local, KERN_OK};
    int once_err = kern_handle_once_execute(&local->once, local_init, &args);
   
    if(once_err) kernerr = once_err;
    else if(args.err) kernerr = args.err;

    if(once_err || args.err) {
        free(*localp);
        *localp = NULL;
        return NULL;
    }

    local_specific *ls = kern_handle_key_getspecific(&local->key);
    if(ls) return ls->attr;

    local->relase = relase;

    ls = malloc(sizeof(local_specific));
    if(!ls) {
        kernerr = KERN_OUT_OF_MEMORY;
        free(*localp);
        *localp = NULL;
        return NULL;
    }

    ls->local = local;
    ls->attr = malloc(size);

    if(!ls->attr) {
        kernerr = KERN_OUT_OF_MEMORY;
        free(ls);
        free(*localp);
        *localp = NULL;
        return NULL;
    }

    int err = atexit_track_pointer(ls, local_free);
    if(err) {
        kernerr = err;
        free(ls->attr);
        free(ls);
        free(*localp);
        *localp = NULL;
        return NULL;
    }

    kern_handle_key_setspecific(&local->key, ls);
    if(init) init(local);

    return ls->attr;
}

struct kern_shared {
    kern_handle_once once;
    void *ptr;
    
};

struct kern_thread {
    kern_handle_thread handle;
    kern_job job;
    void *arg;
};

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

struct kern_team {
    kern_handle_thread *threads;
    size_t count;
    kern_handle_event event;
    kern_handle_lock lock;
    kern_job job;
    void *arg;
};

typedef struct {
    kern_team *team;
    size_t id;
    int err;
} thread_info;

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

kern_team *kern_parallel(size_t count, kern_job job, void *arg) {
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

    kern_team *team = malloc(sizeof(kern_team));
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

void kern_syncronize(kern_team *team) {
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

size_t kern_getnum(void) {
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

typedef struct {
    kern_team *threads;
    job_queue queue;
    kern_handle_event event;
    kern_handle_lock lock;
    size_t active_tasks;
} thread_unit;

static thread_unit thread_pool = {0};

static void accept_request(void *arg) {
    (void)(arg);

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
            kern_handle_event_broadcast(&thread_pool.event, thread_pool.threads->count);
        }

        kern_handle_lock_leave(&thread_pool.lock);
    }
}

void kern_setup(size_t num) {
    if(thread_pool.threads || num == 0) return;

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

    for(size_t n = 0; n < thread_pool.threads->count; n++) {
        queue_item item = {accept_request, NULL};
        int err = queue_put_job(&thread_pool.queue, &item);
        
        if(err) {
            kernerr = err;
            kern_handle_lock_leave(&thread_pool.lock);
            return;
        }
    }

    kern_handle_event_broadcast(&thread_pool.event, thread_pool.threads->count);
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
