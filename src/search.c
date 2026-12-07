#include "foundations.h"

#include <stddef.h>

int binary_search_int(const int *values, size_t length, int target) {
    if (values == NULL) return -1;
    size_t low = 0;
    size_t high = length;
    while (low < high) {
        size_t middle = low + (high - low) / 2;
        if (values[middle] == target) return (int)middle;
        if (values[middle] < target) low = middle + 1;
        else high = middle;
    }
    return -1;
}
