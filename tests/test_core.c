#include "foundations.h"

#include <assert.h>
#include <stdio.h>

static void test_vector_growth(void) {
    IntVector vector;
    assert(vector_init(&vector, 1) == 0);
    for (int i = 0; i < 100; ++i) assert(vector_push(&vector, i * 2) == 0);
    assert(vector.size == 100);
    assert(vector.capacity >= vector.size);
    assert(vector.data[99] == 198);
    vector_free(&vector);
    assert(vector.data == NULL && vector.size == 0);
}

static void test_binary_search(void) {
    int values[] = {-9, -2, 0, 4, 8, 13, 21};
    assert(binary_search_int(values, 7, -9) == 0);
    assert(binary_search_int(values, 7, 13) == 5);
    assert(binary_search_int(values, 7, 7) == -1);
}

static void test_merge_sort(void) {
    int values[] = {8, 3, 3, -1, 12, 0, 5, 2};
    int expected[] = {-1, 0, 2, 3, 3, 5, 8, 12};
    merge_sort_int(values, 8);
    for (int i = 0; i < 8; ++i) assert(values[i] == expected[i]);
    merge_sort_int(NULL, 0);
}

int main(void) {
    test_vector_growth();
    test_binary_search();
    test_merge_sort();
    puts("PASS: CS Foundations Lab core tests");
    return 0;
}
