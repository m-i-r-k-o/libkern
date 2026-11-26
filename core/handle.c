#define KERN_HANDLE_ONCE
#include "kern/handle.h"

#include "kern/error.h"

#include <stdlib.h>

typedef struct {
    kern_handle_once_routine routine;
    void *arg;
} once_wrapper_routine_args;

#ifdef _WIN32
static BOOL CALLBACK once_wrapper_routine(PINIT_ONCE once, LPVOID ptr, LPVOID *context) {
    (void)(once);
    (void)(context);

    once_wrapper_routine_args *args = ptr;
    args->routine(args->arg);

    return TRUE;
}
#else
/**
 * @brief Chiave TLS (Thread-Local Storage) globale e interna
 * 
 * Utilizzata in ambiente POSIX per aggirare il limite di @c pthread_once 
 * (che non accetta argomenti), funziona come un "canale" sicuro per passare 
 * i parametri alla routine di inizializzazione specifica del thread corrente
 */
static pthread_key_t once_arg_key;

static inline void once_arg_key_init(void) {
    pthread_key_create(&once_arg_key, free);
}

static void **once_get_arg_ptr(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, once_arg_key_init);

    void **ptr = pthread_getspecific(once_arg_key);
    if(ptr) return ptr;
    
    ptr = malloc(sizeof(void*));
    if(!ptr) return NULL;

    pthread_setspecific(once_arg_key, ptr);
    return ptr;
}

static void once_wrapper_routine(void) {
    once_wrapper_routine_args *args = *once_get_arg_ptr();
    args->routine(args->arg);
}
#endif

int kern_handle_once_execute(kern_handle_once *once, kern_handle_once_routine routine, void *arg) {
    once_wrapper_routine_args args = {routine, arg};

    #ifdef _WIN32
        BOOL res = InitOnceExecuteOnce(&once->native, once_wrapper_routine, &args, NULL);
        if(res == FALSE) return KERN_NO_SYS_RESOURCE;
    #else
        void **ptr = once_get_arg_ptr();
        if(!ptr) return KERN_OUT_OF_MEMORY;
        *ptr = &args;
        int err = pthread_once(&once->native, once_wrapper_routine);
        if(err) return KERN_NO_SYS_RESOURCE;
    #endif

    return KERN_OK;
}
