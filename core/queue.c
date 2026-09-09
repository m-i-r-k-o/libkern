#include "internal.h"

#include "kern/error.h"

#include <string.h>
#include <stdlib.h>

int queue_put_job(job_queue *queue, const queue_item *item) {
    if(queue->next == queue->cursor) {
        size_t newsiz = (queue->capacity < 4) ? 4 : (queue->capacity * 2);
        queue_item *newdat = malloc(newsiz * sizeof(queue_item));
        if(!newdat) return KERN_OUT_OF_MEMORY;

        if(queue->items) {
            size_t first_part = queue->capacity - queue->cursor;
            memcpy(newdat, queue->items + queue->cursor, first_part * sizeof(queue_item));

            memcpy(newdat + first_part, queue->items, queue->next * sizeof(queue_item));
            free(queue->items);
        }

        queue->items = newdat;
        queue->cursor = 0;
        queue->next = queue->length;
        queue->capacity = newsiz;
    }

    queue->items[queue->next] = *item;

    queue->next++;
    queue->next %= queue->capacity;
    queue->length++;

    return KERN_OK;
}

void queue_get_job(queue_item *item, job_queue *queue) {
    if(queue->length == 0) return;

    *item = queue->items[queue->cursor];

    queue->cursor++;
    queue->cursor %= queue->capacity;
    queue->length--;
}
