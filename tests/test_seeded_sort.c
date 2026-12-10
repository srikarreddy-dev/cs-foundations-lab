#include "foundations.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int compare(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void) {
    uint32_t state = UINT32_C(42);
    for (size_t n = 1; n <= 256; ++n) {
        int actual[256], expected[256];
        for (size_t i = 0; i < n; ++i) {
            state = state * UINT32_C(1664525) + UINT32_C(1013904223);
            actual[i] = expected[i] = (int)(state % 201u) - 100;
        }
        merge_sort_int(actual, n);
        qsort(expected, n, sizeof(expected[0]), compare);
        for (size_t i = 0; i < n; ++i) assert(actual[i] == expected[i]);
        for (size_t i = 0; i < n; ++i) {
            int found = binary_search_int(actual, n, expected[i]);
            assert(found >= 0 && (size_t)found < n && actual[found] == expected[i]);
        }
    }
    puts("PASS: seed=42, 256 sort/search exercises");
    return 0;
}
