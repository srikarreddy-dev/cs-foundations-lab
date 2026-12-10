#include "foundations.h"
#include <assert.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int parse_unsigned(const char *text, unsigned long long max, unsigned long long *out) {
    if (*text == '\0' || strspn(text, "0123456789") != strlen(text)) return 0;
    errno = 0;
    char *end = NULL;
    unsigned long long value = strtoull(text, &end, 10);
    if (errno || *end || value > max) return 0;
    *out = value;
    return 1;
}

int main(int argc, char **argv) {
    unsigned long long seed = 42, exercises = 256;
    if (argc != 1 && (argc != 3 || !parse_unsigned(argv[1], UINT32_MAX, &seed)
            || !parse_unsigned(argv[2], 256, &exercises) || exercises == 0)) {
        fputs("usage: test_seeded_sort [seed max_length]\n", stderr);
        return 2;
    }
    uint32_t state = (uint32_t)seed;
    for (size_t n = 1; n <= (size_t)exercises; ++n) {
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
    if (argc == 1) puts("PASS: seed=42, 256 sort/search exercises");
    else printf("{\"schema_version\":1,\"seed\":%llu,\"exercises\":%llu,\"passed\":true}\n",
                seed, exercises);
    return 0;
}
