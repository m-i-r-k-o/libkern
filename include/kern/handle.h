/**
 * @file handle.h
 * @author Mirko Vitolo
 * @date 6 settembre 2026
 * 
 * @brief handle che costituiscono il livello di astrazione interno per la scrittura di thread cross-platform 
 * 
 * @note Questo file puo' essere incluso a parte con @code{.c} #include <kern/handle.h> @endcode per gestire i thread a basso livello
 */

#ifndef KERN_HANDLE_H
#define KERN_HANDLE_H

#include "kern/error.h"

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <pthread.h>
#endif

/** @{ */

/**
 * @def KERN_HANDLE_KEY_FN
 * @brief Convenzione di chiamata per i distruttori dei dati specifici del thread.
 * @note Si espande in @c WINAPI su window, vuoto su POSIX
*/

/**
 * @def KERN_HANDLE_ONCE_INIT
 * @brief Inizializzatore statico per i blocchi di esecuzione singola (once).
 * @note Si espande in @c INIT_ONCE_STATIC_INIT in Windows e @c PTHREAD_ONCE_INIT su POSIX.
 */

/**
 * @def KERN_HANDLE_THREAD_FN
 * @brief Convenzione di chiamata per i punti di ingresso dei thread.
 * @note Si espande in @c WINAPI su Windows, vuoto su POSIX.
 */

/**
 * @def KERN_HANDLE_THREAD_EXIT
 * @brief Valore di ritorno standard per terminare un thread.
 * @note Si espande in @c 0 (DWORD) su Windows e @c NULL (void*) su POSIX.
 */

#ifdef _WIN32
    #define KERN_HANDLE_KEY_FN WINAPI
    #define KERN_HANDLE_ONCE_INIT {INIT_ONCE_STATIC_INIT}
    #define KERN_HANDLE_THREAD_FN WINAPI
    #define KERN_HANDLE_THREAD_EXIT (DOWRD)(0)
#else
    #define KERN_HANDLE_KEY_FN
    #define KERN_HANDLE_ONCE_INIT {PTHREAD_ONCE_INIT}
    #define KERN_HANDLE_THREAD_FN
    #define KERN_HANDLE_THREAD_EXIT NULL
#endif

/** @} */

#ifndef KERN_HANDLE_SPIN_COUNT
/**
 * @brief Numero di cicli per lo spinlock che esegue @ref kern_handle_lock prima di bloccare il mutex
 * 
 * @note Uno spinlock tra 100 e 1000 cicli rende piu' veloci i blochi di lock con operazioni di diversa complessita'
 */
#define KERN_HANDLE_SPIN_COUNT 400
#endif

/**
 * @brief Tipo di funzione da far eseguire una sola volta all'handle @ref kern_handle_once
 * 
 * @param arg Argomenti opzionali da passare alla funzione
 */
typedef void (*kern_handle_once_routine)(void *arg);

/**
 * @brief Tipo di funzione da far eseguire a @ref kern_handle_key per liberare la memoria thread-local allocata
 * 
 * @param ptr Puntatore alla memoria allocata
 */
typedef void (KERN_HANDLE_KEY_FN *kern_handle_key_free)(void *ptr);

/** @brief Tipo utilizzato come valore di ritorno dalla funzione di @ref kern_handle_thread */
typedef
#ifdef _WIN32
    DWORD;
#else
    void*
#endif
kern_handle_thread_ret;

/**
 * @brief Tipo di funzione che viene utilizzata da @ref kern_handle_thread
 * 
 * @param arg Parametro passato al thread al momento della creazione
 * 
 * @return Valore di uscita del thread
 */
typedef kern_handle_thread_ret (KERN_HANDLE_THREAD_FN *kern_handle_thread_routine)(void *arg);

/**
 * @brief Wrapper per un mutex (mutua esclusione).
 * 
 * Astrae i meccanismi di blocco per proteggere l'accesso concorrente 
 * alle sezioni critiche.
 * 
 * @note Utilizza @c CRITICAL_SECTION su Windows e @c pthread_mutex_t su POSIX.
 */
typedef struct {
#ifdef _WIN32
    CRITICAL_SECTION native;
#else
    pthread_mutex_t native;
#endif
} kern_handle_lock;

/**
 * @brief Wrapper per una variabile di condizione o evento.
 * 
 * Permette ai thread di sospendere l'esecuzione in attesa che si 
 * verifichi una specifica condizione.
 * 
 * @note Utilizza un @c HANDLE a un evento su Windows e @c pthread_cond_t su POSIX.
 */
typedef struct {
#ifdef _WIN32
    HANDLE native;
#else
    pthread_cond_t native;
#endif
} kern_handle_event;

/**
 * @brief Wrapper per una chiave di Thread-Local Storage (TLS).
 * 
 * Fornisce un identificatore per allocare e accedere a dati specifici 
 * e isolati per ogni singolo thread.
 * 
 * @note Utilizza una @c DWORD su Windows e @c pthread_key_t su POSIX.
 */
typedef struct {
#ifdef _WIN32
    DWORD native;
#else
    pthread_key_t native;
#endif
} kern_handle_key;

/**
 * @brief Wrapper per il controllo dell'inizializzazione singola (once).
 * 
 * Struttura di controllo usata per garantire che una determinata funzione 
 * di setup venga eseguita esattamente una volta, anche in contesti multi-thread.
 * 
 * @note Utilizza @c INIT_ONCE su Windows e @c pthread_once_t su POSIX.
 */
typedef struct {
#ifdef _WIN32
    INIT_ONCE native;
#else
    pthread_once_t native;
#endif
} kern_handle_once;

/**
 * @brief Wrapper per il descrittore di un thread.
 * 
 * Rappresenta l'identificatore (handle) di un thread in esecuzione, 
 * necessario per operazioni come il join o la cancellazione.
 * 
 * @note Utilizza un @c HANDLE su Windows e @c pthread_t su POSIX.
 */
typedef struct {
#ifdef _WIN32
    HANDLE native;
#else
    pthread_t native;
#endif
} kern_handle_thread;

/**
 * @brief Inizializza un oggetto lock.
 * 
 * @param lock Puntatore alla struttura lock da inizializzare.
 * 
 * @retval KERN_OK Se l'inizializzazione ha successo.
 * @retval KERN_NO_SYS_RESOURCE Se non ci sono risorse sufficienti per creare il lock.
 */
static inline int kern_handle_lock_init(kern_handle_lock *lock) {
#ifdef _WIN32
    BOOL success = InitializeCriticalSectionEx(
        &lock->native, KERN_HANDLE_SPIN_COUNT, CRITICAL_SECTION_NO_FAIL
    );

    if(!success) return KERN_NO_SYS_RESOURCE;
#else
    int err = pthread_mutex_init(&lock->native, NULL);
    if(err) return KERN_NO_SYS_RESOURCE;
#endif
    return KERN_OK;
}

/**
 * @brief Distrugge un oggetto lock, liberando le risorse associate.
 * 
 * @param lock Puntatore al lock da distruggere.
 */
static inline void kern_handle_lock_destroy(kern_handle_lock *lock) {
#ifdef _WIN32
    DeleteCriticalSection(&lock->native);
#else
    pthread_mutex_destroy(&lock->native);
#endif
}

/**
 * @brief Acquisisce (blocca) il lock.
 * 
 * @note Se il lock è già acquisito da un altro thread, il thread chiamante errà bloccato fino a quando il lock non torna disponibile.
 * 
 * @param lock Puntatore al lock da acquisire.
 */
static inline void kern_handle_lock_enter(kern_handle_lock *lock) {
#ifdef _WIN32
    EnterCriticalSection(&lock->native);
#else
    /** Spinlock */
    for(size_t n = 0; n < KERN_HANDLE_SPIN_COUNT; n++) {
        if(pthread_mutex_trylock(&lock->native)) return;
    }

    pthread_mutex_lock(&lock->native);
#endif
}

/**
 * @brief Rilascia (sblocca) un lock precedentemente acquisito.
 * 
 * @param lock Puntatore al lock da rilasciare.
 */
static inline void kern_handle_lock_leave(kern_handle_lock *lock) {
#ifdef _WIN32
    LeaveCriticalSection(&lock->native);
#else
    pthread_mutex_unlock(&lock->native);
#endif
}

/**
 * @brief Inizializza un evento per la sincronizzazione.
 * 
 * @param event Puntatore all'evento da inizializzare.
 * 
 * @retval KERN_OK Se l'inizializzazione ha successo.
 * @retval KERN_NO_SYS_RESOURCE Se le risorse del sistema sono insufficienti.
 */
static inline int kern_handle_event_init(kern_handle_event *event) {
#ifdef _WIN32
    event->native = CreateSemaphore(NULL, 0, LONG_MAX, NULL);
    if(!event->native) return KERN_NO_SYS_RESOURCE;
#else
    int err = pthread_cond_init(&event->native, NULL);
    if(err) return KERN_NO_SYS_RESOURCE;
#endif
    return KERN_OK;
}

/**
 * @brief Distrugge un evento liberandone le risorse.
 * 
 * @param event Puntatore all'evento da distruggere.
 */
static inline void kern_handle_event_destroy(kern_handle_event *event) {
#ifdef _WIN32
    CloseHandle(event->native);
#else
    pthread_cond_destroy(&event->native);
#endif
}

/**
 * @brief Attende che un evento venga segnalato.
 * 
 * Rilascia temporaneamente il @p lock e sospende il thread corrente. 
 * Quando l'evento viene segnalato, il thread si risveglia e riacquisisce automaticamente il @p lock.
 * 
 * @param event Puntatore all'evento da attendere.
 * @param lock Puntatore al lock correntemente detenuto dal thread.
 */
static inline void kern_handle_event_wait(kern_handle_event *event, kern_handle_lock *lock) {
#ifdef _WIN32
    LeaveCriticalSection(&lock->native);
    WaitForSingleObject(event->native, INFINITE);
    EnterCriticalSection(&lock->native);
#else
    pthread_cond_wait(&event->native, &lock->native);
#endif
}

/**
 * @brief Segnala un evento per risvegliare un singolo thread in attesa.
 * 
 * @param event Puntatore all'evento da segnalare.
 */
static inline void kern_handle_event_signal(kern_handle_event *event) {
#ifdef _WIN32
    ReleaseSemaphore(event->native, 1, NULL);
#else
    pthread_cond_signal(&event->native);
#endif
}

/**
 * @brief Risveglia molteplici thread in attesa sull'evento.
 * 
 * @param event Puntatore all'evento da segnalare.
 * @param num Numero di thread da risvegliare (rilevante principalmente su Windows; su POSIX fa un broadcast a tutti).
 */
static inline void kern_handle_event_broadcast(kern_handle_event *event, size_t num) {
    if(num == 0) return;
#ifdef _WIN32
    ReleaseSemaphore(event->native, (LONG)(num), NULL);
#else
    (void)(num);
    pthread_cond_broadcast(&event->native);
#endif
}

/**
 * @brief Crea una chiave per accedere alla memoria thread-local.
 * 
 * @param key Puntatore alla chiave da inizializzare.
 * @param destroy Funzione di callback facoltativa invocata alla terminazione del thread per liberare la memoria.
 * 
 * @retval KERN_OK Se la chiave è creata con successo.
 * @retval KERN_NO_SYS_RESOURCE In caso di superamento del limite delle chiavi disponibili o errore di sistema.
 */
static inline int kern_handle_key_init(kern_handle_key *key, kern_handle_key_free destroy) {
#ifdef _WIN32
    key->native = FlsAlloc(destroy);
    if(key->native == FLS_OUT_OF_INDEXES) return KERN_NO_SYS_RESOURCE;
#else
    int status = pthread_key_create(&key->native, destroy);
    if(status) return KERN_NO_SYS_RESOURCE;
#endif
    return KERN_OK;
}

/**
 * @brief Distrugge una chiave TLS.
 * 
 * @param key Puntatore alla chiave da distruggere.
 */
static inline void kern_handle_key_destroy(kern_handle_key *key) {
#ifdef _WIN32
    FlsFree(key->native);
#else
    pthread_key_delete(key->native);
#endif
}

/**
 * @brief Recupera il valore associato alla chiave nel contesto del thread corrente.
 * 
 * @param key Puntatore alla chiave TLS.
 * 
 * @return Puntatore al dato thread-local precedentemente salvato.
 */
static inline void *kern_handle_key_getspecific(kern_handle_key *key) {
#ifdef _WIN32
    return FlsGetValue(key->native);
#else
    return pthread_getspecific(key->native);
#endif
}

/**
 * @brief Associa un valore specifico per il thread corrente alla chiave fornita.
 * 
 * @param key Puntatore alla chiave TLS.
 * @param val Puntatore ai dati da memorizzare.
 */
static inline void kern_handle_key_setspecific(kern_handle_key *key, void *val) {
#ifdef _WIN32
    FlsSetValue(key->native, val);
#else
    pthread_setspecific(key->native, val);
#endif
}

/**
 * @brief Inizializza una struttura di controllo per l'esecuzione garantita una sola volta.
 * 
 * @param once Puntatore alla struttura once.
 */
static inline void kern_handle_once_init(kern_handle_once *once) {
#ifdef _WIN32
    InitOnceInitialize(&once->native);
#else
    static const pthread_once_t once_template = PTHREAD_ONCE_INIT;
    once->native = once_template;
#endif
}

/**
 * @brief Esegue in modo sicuro una funzione di inizializzazione una sola volta.
 * 
 * @details **Gestione avanzata degli argomenti cross-platform:**
 * Poiché POSIX (`pthread_once`) non consente di passare parametri alla routine, 
 * questa funzione sfrutta una struttura temporanea locale allo stack (`args`) 
 * e la mappa nel Thread-Local Storage (TLS) prima di attivare il meccanismo di blocco. 
 * In questo modo si garantisce il supporto ai parametri sia su Windows che su POSIX 
 * senza race conditions tra thread concorrenti.
 * 
 * @param once Struttura di controllo dell'esecuzione singola.
 * @param routine La funzione di callback da eseguire una sola volta.
 * @param arg Parametro opzionale da passare alla @p routine.
 * 
 * @retval KERN_OK Se l'esecuzione ha successo (o se era già stata eseguita in precedenza).
 * @retval KERN_NO_SYS_RESOURCE Se si verificano errori di sistema.
 * @retval KERN_OUT_OF_MEMORY Se fallisce l'allocazione interna della memoria TLS (solo POSIX).
 */
int kern_handle_once_execute(kern_handle_once *once, kern_handle_once_routine routine, void *arg);

/**
 * @brief Crea e avvia un nuovo thread d'esecuzione.
 * 
 * @param thread Puntatore all'oggetto thread da inizializzare.
 * @param routine Funzione entry point che il nuovo thread eseguirà.
 * @param arg Argomento opzionale da passare alla @p routine.
 * 
 * @retval KERN_OK Se il thread è stato avviato correttamente.
 * @retval KERN_NO_SYS_RESOURCE Se non è stato possibile creare il thread.
 */
static inline int kern_handle_thread_create(kern_handle_thread *thread, kern_handle_thread_routine routine, void *arg) {
#ifdef _WIN32
    thread->native = CreateThread(NULL, 0, routine, arg, 0, NULL);
    if(thread->native == INVALID_HANDLE) return KERN_NO_SYS_RESOURCE;
#else
    int err = pthread_create(&thread->native, NULL, routine, arg);
    if(err) return KERN_NO_SYS_RESOURCE;
#endif
    return KERN_OK;
}

/**
 * @brief Attende la terminazione di un thread.
 * 
 * Sospende il thread chiamante finché il thread specificato non termina 
 * la sua esecuzione.
 * 
 * @param thread Puntatore al thread di cui attendere la fine.
 * 
 * @return Il valore di ritorno emesso dal thread tramite @ref kern_handle_thread_exit o il return della routine.
 */
static inline kern_handle_thread_ret kern_handle_thread_join(kern_handle_thread *thread) {
    kern_handle_thread_ret ret;
#ifdef _WIN32
    WaitForSingleObject(thread->native, INFINITE);
    GetExitCoreThread(thread->native, &ret);
    CloseHandle(thread->native);
#else
    pthread_join(thread->native, &ret);
#endif
    return ret;
}

/**
 * @brief Termina volontariamente l'esecuzione del thread corrente.
 * 
 * @note Questa funzione non ritorna. Il thread smette di esistere e restituisce 
 *       al sistema il codice di terminazione predefinito definito da @ref KERN_HANDLE_THREAD_EXIT.
 */
static inline void kern_handle_thread_exit(void) {
#ifdef _WIN32
    ExitThread(KERN_HANDLE_THREAD_EXIT)
#else
    pthread_exit(KERN_HANDLE_THREAD_EXIT);
#endif
}

#endif
