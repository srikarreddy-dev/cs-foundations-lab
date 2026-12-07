#include "foundations.h"

#include <stdint.h>
#include <stdlib.h>

int vector_init(IntVector *vector, size_t initial_capacity) {
    if (vector == NULL) return -1;
    vector->data = NULL;
    vector->size = 0;
    vector->capacity = 0;
    if (initial_capacity == 0) return 0;
    if (initial_capacity > SIZE_MAX / sizeof(int)) return -1;
    vector->data = malloc(initial_capacity * sizeof(int));
    if (vector->data == NULL) return -1;
    vector->capacity = initial_capacity;
    return 0;
}

int vector_push(IntVector *vector, int value) {
    if (vector == NULL) return -1;
    if (vector->size == vector->capacity) {
        size_t next = vector->capacity == 0 ? 4 : vector->capacity * 2;
        if (next < vector->capacity || next > SIZE_MAX / sizeof(int)) return -1;
        int *grown = realloc(vector->data, next * sizeof(int));
        if (grown == NULL) return -1;
        vector->data = grown;
        vector->capacity = next;
    }
    vector->data[vector->size++] = value;
    return 0;
}

void vector_free(IntVector *vector) {
    if (vector == NULL) return;
    free(vector->data);
    vector->data = NULL;
    vector->size = 0;
    vector->capacity = 0;
}
