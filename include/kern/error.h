/**
 * @file error.h
 * @author Mirko Vitolo
 * @date 6 settembre 2026
 * 
 * @brief Errori specifici utilizzati dalla libreria 
 * 
 * @note Questo file puo' essere incluso a parte con @code{.c} #include <kern/error.h> @endcode per sfruttare la variabile thread-local @ref kernerr e trasformare in testo gli errori
 */

#ifndef KERN_ERROR_H
#define KERN_ERROR_H

/**
 * @brief Indicatore di errore thread-local della libreria
 * 
 * Questa macro si espande in un puntatore dereferenziato di tipo @c int
 * comportandosi in modo analogo ad @c errno.
 * Contiene il codice di errore dell'ultima operazione fallita.
 * Il valore iniziale equivale a KERN_OK (0)
 * 
 * @note Il valore e' significativo solo se la funzione precedente ha restituito un codice di errore. le chiamate riuscite non azzerano questo valore
 * 
 * @warning Per conoscere il successo di alcune funzioni e' necessario azzerare la variabile prima di chiamarle e successivamente controllare il valore
 */
#define kernerr (*kern_get_error_ptr())

/** @brief Valori che contiene kernerr */
enum {
    KERN_OK = 0, ///< Serve per resettare kernerr
    KERN_FATAL_ERROR, ///< Errore interno che impedisce l'utilizzo di diverse funzioni
    KERN_INVALID_ARG, ///< Uno o piu' argomenti passati ad una funzione non sono validi
    KERN_OUT_OF_MEMORY, ///< Errore nell'allocazione di memoria
    KERN_NO_SYS_RESOURCE, ///< Il sistema ha esaurito le risorse (thread, mutex, ...)
    KERN_USELESS_WAIT /// E' stata chiamata la funzione kern_wait in un contesto inutile
};

/**
 * @brief Puntatore alla variabile di errore thread-local
 * 
 * @note Questa funzione e' pubblica solamente per l'utilizzo della macro @ref kernerr.
 * 
 * @warning E' sconsigliato e inutile utilizzare direttamente questa funzione
 */
int *kern_get_error_ptr(void);

/**
 * @brief Permette di trasformare un codice di errore in testo
 * 
 * Questa funzione trasforma un codice di errore di @ref kernerr in un testo.
 * Permette di approfondire meglio l'errore o di visualizzarlo a schermo come segnalatore
 * 
 * @param err Codice di errore
 * 
 * @post In caso di errore la marco @ref kernerr viene impostata ai seguenti valori:
 *      - @ref KERN_INVALID_ARG se @p err non e' un valore valido
 * 
 * @return stringa di errore oppure @c NULL in caso di errore
 */
const char *kern_strerr(int err);

#endif
