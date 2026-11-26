#include <kern/once.h>

#include <stdio.h>
#include <stdlib.h>

static int table[] = {12, 43, 124, 34, 122, 1, 99};
static const size_t table_size = sizeof(table) / sizeof(table[0]);

int cmp_int(const void *p1, const void *p2) {
    const int *n1 = p1;
    const int *n2 = p2;
    return *n1 - *n2;
}

void sort_table(void) {
    qsort(table, table_size, sizeof(int), cmp_int);
}

const int *get_ptr_from_table(int num) {
    // da impostare a NULL sempre
    static kern_once *once = NULL;

    // table is sorted only once
    kern_onlyonce(&once, (kern_job)sort_table, NULL);

    return bsearch(&num, table, table_size, sizeof(int), cmp_int);
}
