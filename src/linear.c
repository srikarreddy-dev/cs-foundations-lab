#include "lab.h"
#include <stdlib.h>

int list_append(IntList *list, int value) {
    if (!list || list->size == SIZE_MAX) return -1;
    IntNode *node = malloc(sizeof *node);
    if (!node) return -1;
    *node = (IntNode){value, NULL};
    if (list->tail) list->tail->next = node; else list->head = node;
    list->tail = node; list->size++;
    return 0;
}
int list_remove_first(IntList *list, int value) {
    if (!list) return -1;
    IntNode *previous = NULL;
    for (IntNode *node = list->head; node; node = node->next) {
        if (node->value == value) {
            if (previous) previous->next = node->next; else list->head = node->next;
            if (list->tail == node) list->tail = previous;
            free(node); list->size--; return 1;
        }
        previous = node;
    }
    return 0;
}
void list_free(IntList *list) {
    if (!list) return;
    while (list->head) { IntNode *next = list->head->next; free(list->head); list->head = next; }
    *list = (IntList){0};
}
int stack_pop(IntStack *stack, int *value) {
    if (!stack || !value || !stack->size) return -1;
    *value = stack->data[--stack->size]; return 0;
}
int queue_init(IntQueue *queue, size_t capacity) {
    if (!queue) return -1;
    *queue = (IntQueue){0};
    if (!capacity || capacity > SIZE_MAX / sizeof(int)) return -1;
    queue->data = malloc(capacity * sizeof(int));
    if (!queue->data) return -1;
    queue->capacity = capacity; return 0;
}
int queue_push(IntQueue *queue, int value) {
    if (!queue || !queue->capacity || queue->size == queue->capacity) return -1;
    size_t tail = queue->head;
    if (queue->size >= queue->capacity - tail) tail = queue->size - (queue->capacity - tail);
    else tail += queue->size;
    queue->data[tail] = value; queue->size++; return 0;
}
int queue_pop(IntQueue *queue, int *value) {
    if (!queue || !value || !queue->size) return -1;
    *value = queue->data[queue->head]; queue->head++;
    if (queue->head == queue->capacity) queue->head = 0;
    queue->size--; return 0;
}
void queue_free(IntQueue *queue) {
    if (!queue) return;
    free(queue->data); *queue = (IntQueue){0};
}
