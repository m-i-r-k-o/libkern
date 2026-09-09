# libkern

> Una libreria in C per la gestione portabile dei thread e delle astrazioni di basso livello tra sistemi POSIX e Windows.

## Caratteristiche

* **Zero dipendenze esterne:** Scritta in C puro.
* **Cross-platform:** Astrazione trasparente tra API POSIX (Linux/macOS) e Windows.
* **Sintassi pulita:** Interfaccia intuitiva per la creazione e sincronizzazione dei thread.
* **Utility avanzate:** Funzioni aggiuntive opzionali per scenari complessi.

## Requisiti

* Compilatore C (Compatibile con C99 o superiore)
* Strumento di build: `make`

## Installazione

Clona il repository e compila la libreria statica:

```bash
git clone [https://github.com/m-i-r-k-o/kernlib.git](https://github.com/m-i-r-k-o/kernlib.git)
cd libkern
make
```
## Struttura e Moduli

La libreria è modulare. Puoi includere solo ciò di cui hai bisogno:

* Core Threading: #include <kern/kern.h>
* Gestione Errori: #include <kern/error.h>
* Funzioni Parallele Potenti: #include <kern/extra.h>
* Handle di Basso Livello: #include <kern/handle.h>

## Esempio d'uso

Un esempio rapido sull'utilizzo base della libreria:

```C
#include <stdio.h>
#include <kern/kern.h>

typedef struct {
    int n;
    float f;
    const char *str;
} worker_args;

void thread_worker_from_pool(worker_args *args) {
    printf("thread%zu: ", kern_getnum());
    printf("%d\n%f\n%s\n", args->n, args->f, args->str);
}

int main(void) {
    kern_setup(KERN_CPU);

    worker_args args = {10, 4.5f, "hello"};
    kern_request((job)thread_worker_from_pool, &args);

    kern_close();
    return 0;
}

```
*Nota: Per altri esempi avanzati, consulta le cartelle docs/ ed examples/ all'interno del repository.*

## Licenza

Questo progetto è distribuito sotto licenza MIT. Vedi il file LICENSE per i dettagli.
