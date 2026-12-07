#ifndef FOUNDATIONS_H
#define FOUNDATIONS_H

#include <stddef.h>

typedef struct {
    int *data;
    size_t size;
    size_t capacity;
} IntVector;

int vector_init(IntVector *vector, size_t initial_capacity);
int vector_push(IntVector *vector, int value);
void vector_free(IntVector *vector);

int binary_search_int(const int *values, size_t length, int target);
void merge_sort_int(int *values, size_t length);

#endif
