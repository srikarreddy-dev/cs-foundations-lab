#ifndef LAB_H
#define LAB_H
#include <stddef.h>
#include <stdint.h>
#include "foundations.h"

typedef struct IntNode { int value; struct IntNode *next; } IntNode;
typedef struct { IntNode *head, *tail; size_t size; } IntList;
int list_append(IntList *list, int value);
int list_remove_first(IntList *list, int value);
void list_free(IntList *list);

typedef IntVector IntStack;
int stack_pop(IntStack *stack, int *value);

typedef struct { int *data; size_t capacity, head, size; } IntQueue;
int queue_init(IntQueue *queue, size_t capacity);
int queue_push(IntQueue *queue, int value);
int queue_pop(IntQueue *queue, int *value);
void queue_free(IntQueue *queue);
#endif
