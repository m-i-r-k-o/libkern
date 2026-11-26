#include "private.h"

#include "kern/job.h"
#include "kern/error.h"

#define KERN_HANDLE_LOCK
#define KERN_HANDLE_ONCE
#include "kern/handle.h"

typedef struct {
    void *ptr;
    kern_job free;
} tracker_entry;

typedef struct {
    kern_handle_lock lock;
    tracker_entry *registry;
    size_t count;
    size_t size;
} pointers_tracker;

static pointers_tracker atexit_tracker = {0};

static void tracker_cleanup(void) {
    kern_handle_lock_enter(&atexit_tracker.lock);

    for(size_t n = 0; n < atexit_tracker.count; n++) {
        tracker_entry *entry = &atexit_tracker.registry[n];
        entry->free(entry->ptr);
    }

    free(atexit_tracker.registry);

    kern_handle_lock_leave(&atexit_tracker.lock);
}

static void tracker_setup(void *args) {
    (void)(args);
    int *err = args;
    if(atexit(tracker_cleanup)) *err = KERN_OUT_OF_MEMORY;
}

int atexit_track_pointer(void *ptr, kern_job free) {
    static kern_handle_once once_atexit;

    int once_err = KERN_OK;
    kern_handle_once_execute(&once_atexit, tracker_setup, &once_err);
    if(once_err) return once_err;

    kern_handle_lock_enter(&atexit_tracker.lock);

    if(atexit_tracker.count >= atexit_tracker.size) {
        size_t min_size = atexit_tracker.size < 8 ? 8 : atexit_tracker.size;
        size_t new_size = min_size * 2;

        atexit_tracker.registry = realloc(atexit_tracker.registry, new_size * sizeof(tracker_entry));
        if(!atexit_tracker.registry) return KERN_OUT_OF_MEMORY;
    }

    tracker_entry *entry = &atexit_tracker.registry[atexit_tracker.count++];
    entry->ptr = ptr;
    entry->free = free;

    kern_handle_lock_leave(&atexit_tracker.lock);
    return KERN_OK;
}
