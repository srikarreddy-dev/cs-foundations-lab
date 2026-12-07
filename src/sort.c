#include "foundations.h"

#include <stdlib.h>

static void merge(int *values, int *scratch, size_t left, size_t middle, size_t right) {
    size_t i = left;
    size_t j = middle;
    size_t out = left;
    while (i < middle && j < right) {
        if (values[i] <= values[j]) scratch[out++] = values[i++];
        else scratch[out++] = values[j++];
    }
    while (i < middle) scratch[out++] = values[i++];
    while (j < right) scratch[out++] = values[j++];
    for (size_t k = left; k < right; ++k) values[k] = scratch[k];
}

static void sort_range(int *values, int *scratch, size_t left, size_t right) {
    if (right - left < 2) return;
    size_t middle = left + (right - left) / 2;
    sort_range(values, scratch, left, middle);
    sort_range(values, scratch, middle, right);
    merge(values, scratch, left, middle, right);
}

void merge_sort_int(int *values, size_t length) {
    if (values == NULL || length < 2) return;
    int *scratch = malloc(length * sizeof(int));
    if (scratch == NULL) return; /* API is intentionally void; input remains unchanged on allocation failure. */
    sort_range(values, scratch, 0, length);
    free(scratch);
}
