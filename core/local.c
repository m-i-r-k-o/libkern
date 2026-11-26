#include "kern/local.h"
#include "kern/error.h"
#include "kern/job.h"
#include "private.h"

typedef struct {
    struct kern_local *local;
    int err;
} local_once_args;

typedef struct {
    void *attr;
    kern_job relase;
    struct kern_local *local;
} local_specific;

static void KERN_HANDLE_KEY_FN local_free(void *ptr) {
    local_specific *ls = ptr;
    if(!ls) return;

    if(ls->relase) ls->relase(ls->attr);
    kern_handle_key_destroy(&ls->local->_key);
    free(ls);
}

static void local_init(void *ptr) {
    local_once_args *args = ptr;
    args->err = kern_handle_key_init(&args->local->_key, local_free);
}

void *kern_specific(kern_local local, kern_job init, kern_job relase) {
    if(!local) {
        kernerr = KERN_INVALID_ARG;
        return NULL;
    }

    local_once_args args = {local, KERN_OK};
    int once_err = kern_handle_once_execute(&local->_once, local_init, &args);

    if(once_err) kernerr = once_err;
    else if(args.err) kernerr = args.err;
    if(once_err || args.err) return NULL;

    local_specific *ls = kern_handle_key_getspecific(&local->_key);
    if(ls) return ls->attr;

    ls = malloc(sizeof(local_specific));
    if(!ls) {
        kernerr = KERN_OUT_OF_MEMORY;
        return NULL;
    }

    ls->local = local;
    if(init) init(&ls->attr);
    ls->relase = relase;

    kern_handle_key_setspecific(&local->_key, ls);

    return ls->attr;
}
