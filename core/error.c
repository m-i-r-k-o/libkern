#include "kern/error.h"

#define KERN_HANDLE_KEY
#define KERN_HANDLE_ONCE
#include "kern/handle.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

static kern_handle_key error_key;

static inline void error_key_init(void *arg) {
    int *err = arg;
    *err = kern_handle_key_init(&error_key, free);
}

int *kern_get_error_ptr(void) {
    /** Fallback nel caso in cui @ref kernerr non sia inizializzabile */
    static int fatal = KERN_FATAL_ERROR;

    static kern_handle_once once = KERN_HANDLE_ONCE_INIT;

    int init_err = KERN_OK;
    int once_err = kern_handle_once_execute(&once, error_key_init, &init_err);

    if(init_err || once_err) return &fatal;

    int *ptr = kern_handle_key_getspecific(&error_key);
    if(ptr) return ptr;

    ptr = malloc(sizeof(int));
    if(!ptr) return &fatal;

    *ptr = KERN_OK;
    kern_handle_key_setspecific(&error_key, ptr);

    return ptr;
}

const char *kern_strerr(int err) {
    static const char *const table[] = {
        [KERN_OK] = "kern: no error has occurred",
        [KERN_FATAL_ERROR] = "kern: fatal error has occurred",
        [KERN_INVALID_ARG] = "kern: invalid argument(s) found",
        [KERN_OUT_OF_MEMORY] = "kern: out of memory",
        [KERN_NO_SYS_RESOURCE] = "kern: reached the limit of a system resource",
        [KERN_USELESS_WAIT] = "kern: illogical use of thread wait"
    };

    const size_t nel = sizeof(table) / sizeof(table[0]);

    if(err < 0 || (size_t)(err) >= nel) {
        kernerr = KERN_INVALID_ARG;
        return NULL;
    }

    return table[err];
}
