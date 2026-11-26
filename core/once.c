#include "kern/once.h"
#include "kern/error.h"
#include <stdio.h>

int kern_onlyonce(kern_once once, kern_job job, void *arg) {    
    if(!once || !job) {
        kernerr = KERN_INVALID_ARG;
        return 1;
    }

    int err = kern_handle_once_execute(&once->_handle, job, arg);

    if(err) {
        kernerr = err;
        return 1;
    }

    return 0;
}
