/**
 * @file kern.h
 * @author Mirko Vitolo
 * @date 6 settembre 2026
 *
 * @brief Interfaccia principale per il sistema di threading, concorrenza e gestione delle risorse della libreria
 *
 * @note Questo file modifica la variabile thread-local @ref kernerr situata in kern/error.h
 */
#ifndef KERN_CORE_H
#define KERN_CORE_H

#include <kern/type.h>
#include <kern/once.h>
#include <kern/local.h>

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Recupera o inizializza una variabile Thread-Local Storage (TLS)
 *
 * @param localp Puntatore a un puntatore @ref kern_local (deve essere inizializzato a @c NULL)
 * @param size Dimensione in byte dell'area di memoria da allocare per la variabile
 * @param init Funzione di callback opzionale per l'inizializzazione del valore
 * @param relase Funzione di callback opzionale eseguita alla distruzione della variabile
 *
 * @return Un puntatore al dato thread-local, oppure @c NULL in caso di errore
 *
 * @post In caso di errore la macro @ref kernerr viene impostata ai seguenti valori:
 *      - @ref KERN_INVALID_ARG se @p localp e' NULL o @p size e' uguale a @c 0
 *      - @ref KERN_OUT_OF_MEMORY se l'allocazione dinamica fallisce
 *
 * @note I parametri @p size, @p init e @p relase hanno effetto unicamente alla prima chiamata per istanza; le chiamate successive sullo stesso @p localp li ignoreranno
 */
void *kern_specific(kern_local **localp, size_t size, kern_job init, kern_job relase);

/**
 * @brief Crea e avvia un singolo thread d'esecuzione asincrono
 *
 * @param job Funzione entry point che il thread eseguirà
 * @param arg Argomento opzionale da passare alla funzione @p job
 *
 * @post In caso di errore la macro @ref kernerr viene impostata ai seguenti valori:
 *      - @ref KERN_INVALID_ARG se @p job e' @c NULL
 *      - @ref KERN_OUT_OF_MEMORY se l'allocazione dinamica fallisce
 *
 * @return Un puntatore all'oggetto @ref kern_thread creato, oppure @c NULL in caso di errore
 */

/**
 * @brief Attende la terminazione di un thread specifico e ne libera le risorse associate
 *
 * @param thread Puntatore al thread da attendere e distruggere
 */

/**
 * @brief Istanzia e avvia un gruppo (team) di thread paralleli
 *
 * @param num Numero di thread da istanziare nel team
 * @param job Funzione che ciascun thread del team eseguirà
 * @param arg Argomento opzionale da passare alla funzione dei thread
 *
 * @post In caso di errore la macro @ref kernerr viene impostata ai seguenti valori:
 *      - @ref KERN_INVALID_ARG se num e' @c 0 o job e' @c NULL
 *      - @ref KERN_OUT_OF_MEMORY se l'allocazione dinamica fallisce
 *
 * @return Un puntatore al team creato, oppure @c NULL in caso di errore
 */
kern_team *kern_parallel(size_t num, kern_job job, void *arg);

/**
 * @brief Attende la terminazione di tutti i thread appartenenti a un team e ne libera le risorse
 *
 * @param team Puntatore al team di thread da sincronizzare
 *
 * @post In caso di errore la macro @ref kernerr viene impostata ai seguenti valori:
 *      - @ref KERN_INVALID_ARG se team e' @c NULL
 */
void kern_syncronize(kern_team *team);

/**
 * @brief Ottiene l'identificativo numerico (indice) del thread corrente all'interno del proprio contesto
 *
 * @return L'indice numerico del thread
 */
size_t kern_getnum(void);

/**
 * @brief Sospende il thread corrente finché una condizione esterna non cambia
 *
 * @note Tipicamente utilizzata all'interno di un ciclo di controllo, ad esempio:
 *       @code while(cond) kern_wait(); @endcode
 *       Funziona correttamente solo se chiamata da un thread residente all'interno di un team parallelo
 */
void kern_wait(void);

/**
 * @brief Termina volontariamente l'esecuzione del thread corrente
 *
 * @post In caso di errore la macro @ref kernerr viene impostata ai seguenti valori:
 *      - @ref KERN_USELESS_WAIT se la funzione viene chiamata in un thread asincrono
 *
 * @return Il codice di uscita standard definito da @ref KERN_HANDLE_THREAD_EXIT (situato in kern/handle.h)
 */
void kern_exit(void);

/**
 * @brief Inizializza la thread pool globale della libreria
 *
 * @param num Numero di thread da pre-allocare e avviare nella pool
 */
void kern_setup(size_t num);

/**
 * @brief Libera tutte le risorse allocate dalla thread pool e la arresta
 */
void kern_close(void);

/**
 * @brief Assegna un nuovo job da eseguire a un thread disponibile nella thread pool
 *
 * @param job Funzione di callback da eseguire
 * @param arg Argomento opzionale da passare al job
 *
 * @post In caso di errore la macro @ref kernerr viene impostata ai seguenti valori:
 *      - @ref KERN_INVALID_ARG se @p job e' @c NULL
 *
 * @note Non viene chiamata @ref kern_setup la chiusura e il setup viengono eseguiti autometicamente con @ref KERN_CPU
 */
void kern_request(kern_job job, void *arg);

/**
 * @brief Sospende l'esecuzione finché tutti i job attualmente assegnati alla thread pool non sono stati completati.
 */
void kern_barrier(void);

#endif
