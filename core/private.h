#ifndef PRIVATE_H
#define PRIVATE_H

#include "kern/job.h"

#include <stddef.h>
#include <stdlib.h>

/**
 * @brief Registra un puntatore e la sua funzione di rilascio per la pulizia automatica all'uscita del programma
 * 
 * Questa funzione traccia dinamicamente le risorse allocate. Sfrutta un meccanismo 
 * thread-safe basato su @ref kern_handle_once per inizializzare automaticamente il sistema 
 * di registrazione e agganciare la pulizia globale tramite @c atexit alla prima chiamata
 * 
 * @param ptr Puntatore alla risorsa da tracciare e liberare alla chiusura
 * @param free Funzione di callback (del tipo @ref kern_job) responsabile della deallocazione del puntatore
 * 
 * @retval KERN_OK Se la registrazione è avvenuta con successo
 * @retval KERN_OUT_OF_MEMORY Se fallisce l'allocazione dinamica per espandere il registro interno o se fallisce l'inizializzazione di sistema
 * 
 * @warning Se la funzione restituisce un errore di memoria, il blocco di lock viene rilasciato ma lo stato del registro potrebbe non aver acquisito la nuova voce
 */
// int atexit_track_pointer(void *ptr, kern_job free);

/** @brief Rappresenta un singolo lavoro (job) da eseguire all'interno della coda */
typedef struct {
    kern_job job; ///< Puntatore alla funzione di callback da eseguire
    void *arg; ///< Argomento opzionale da passare alla funzione @p job
} queue_item;

/**
 * @brief Coda circolare dinamica per la gestione dei job.
 * 
 * Implementa un buffer circolare ridimensionabile automaticamente 
 * per memorizzare e smistare i compiti in modo efficiente
 */
typedef struct {
    queue_item *items;
    size_t cursor;
    size_t next;
    size_t length;
    size_t capacity;
} job_queue;

/**
 * @brief Inizializza una nuova coda di lavoro impostandola a uno stato vuoto
 * 
 * @param queue Puntatore alla coda da inizializzare
 */
static inline void job_queue_init(job_queue *queue) {
    queue->items = NULL;
    queue->cursor = 0;
    queue->next = 0;
    queue->length = 0;
    queue->capacity = 0;
}

/**
 * @brief Distrugge la coda di lavoro liberando la memoria allocata per gli elementi
 * 
 * @param queue Puntatore alla coda da ripulire
 */
static inline void job_queue_delete(job_queue *queue) {
    if(queue->items) free(queue->items);
}

/**
 * @brief Restituisce il numero corrente di elementi presenti nella coda
 * 
 * @param queue Puntatore alla coda da ispezionare
 * 
 * @return Il numero di job attualmente in attesa
 */
static inline size_t job_queue_length(const job_queue *queue) {
    return queue->length;
}

/**
 * @brief Inserisce un nuovo job all'interno della coda
 * 
 * Se la coda è piena, la capacità viene automaticamente raddoppiata 
 * (partendo da un minimo di 4 elementi) e il buffer circolare viene riorganizzato
 * 
 * @param queue Puntatore alla coda in cui inserire l'elemento
 * @param item Puntatore al job da aggiungere
 * 
 * @retval KERN_OK Se l'inserimento è avvenuto con successo.
 * @retval KERN_OUT_OF_MEMORY Se fallisce l'allocazione dinamica per l'espansione del buffer
 */
int queue_put_job(job_queue *queue, const queue_item *item);

/**
 * @brief Preleva il prossimo job disponibile dalla coda
 * 
 * Estrae l'elemento in testa e lo copia nel puntatore fornito. 
 * Se la coda è vuota, l'operazione non ha effetto e il parametro @p item non viene modificato
 * 
 * @param item Puntatore alla struttura in cui verrà copiato il job estratto
 * @param queue Puntatore alla coda da cui prelevare l'elemento
 */
void queue_get_job(queue_item *item, job_queue *queue);

#endif
