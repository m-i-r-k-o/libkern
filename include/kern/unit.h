#ifndef KERN_UNIT_H
#define KERN_UNIT_H

#include <stddef.h>

#include <kern/job.h>
#include <kern/thread.h>

/** @brief Numero ottimale di thread per operazioni intensive sulla CPU */
#define KERN_CPU (kern_cores())

/** @brief Numero ottimale di thread per operazioni di I/O (raddoppia i core) */
#define KERN_TIO (kern_cores() * 2)

/** @brief Numero bilanciato di thread per carichi di lavoro misti (CPU e I/O) */
#define KERN_MIX (kern_cores() + kern_cores() / 2)

size_t kern_cores(void);

void kern_setup(size_t num);

void kern_close(void);

void kern_request(kern_job job, void *arg);

void kern_barrier(void);

#endif
