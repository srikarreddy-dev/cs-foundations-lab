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
typedef struct { int key, value; unsigned char state; } HashSlot;
typedef struct { HashSlot *slots; size_t capacity, size, used; } IntHash;
int hash_init(IntHash *map);
int hash_put(IntHash *map, int key, int value);
int hash_get(const IntHash *map, int key, int *value);
int hash_remove(IntHash *map, int key);
void hash_free(IntHash *map);

typedef struct TreeNode { int key; struct TreeNode *left, *right; } TreeNode;
int tree_insert(TreeNode **root, int key);
int tree_contains(const TreeNode *root, int key);
int tree_remove(TreeNode **root, int key);
void tree_free(TreeNode **root);
/* Directed graph, adjacency matrix: -1 means absent; nonnegative weights allowed. */
typedef struct { size_t n; int *weights; } Graph;
int graph_init(Graph *graph, size_t vertices);
int graph_edge(Graph *graph, size_t from, size_t to, int weight);
void graph_free(Graph *graph);
int graph_bfs(const Graph *graph, size_t start, IntVector *order);
int graph_dfs(const Graph *graph, size_t start, IntVector *order);
int graph_dijkstra(const Graph *graph, size_t start, int64_t *distance, size_t length);
/* 0: success, 1: cycle, -1: invalid/allocation failure. */
int graph_topological(const Graph *graph, IntVector *order);
/* Fixed-size arena: aligned first-fit allocation, split and adjacent coalescing. */
typedef struct ArenaBlock ArenaBlock;
typedef struct { void *memory; size_t capacity; ArenaBlock *first; } Arena;
typedef struct { size_t allocated, free_bytes, largest_free, blocks; } ArenaStats;
int arena_init(Arena *arena, size_t bytes);
void *arena_alloc(Arena *arena, size_t bytes);
int arena_release(Arena *arena, void *pointer);
ArenaStats arena_stats(const Arena *arena);
void arena_destroy(Arena *arena);
#endif
