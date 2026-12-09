#include "lab.h"
#include <stdlib.h>

static uint32_t mix(int key) {
    uint32_t x = (uint32_t)key;
    x ^= x >> 16; x *= UINT32_C(0x7feb352d); x ^= x >> 15;
    x *= UINT32_C(0x846ca68b); return x ^ (x >> 16);
}
static size_t probe(const IntHash *map, int key, int *found) {
    size_t mask = map->capacity - 1, first_dead = SIZE_MAX;
    size_t index = (size_t)mix(key) & mask;
    *found = 0;
    for (size_t i = 0; i < map->capacity; ++i, index = (index + 1) & mask) {
        HashSlot slot = map->slots[index];
        if (slot.state == 0) return first_dead == SIZE_MAX ? index : first_dead;
        if (slot.state == 2) { if (first_dead == SIZE_MAX) first_dead = index; }
        else if (slot.key == key) { *found = 1; return index; }
    }
    return first_dead;
}
int hash_init(IntHash *map) {
    if (!map) return -1;
    *map = (IntHash){0}; map->slots = calloc(16, sizeof *map->slots);
    if (!map->slots) return -1;
    map->capacity = 16; return 0;
}
static int rebuild(IntHash *map, size_t capacity) {
    if (capacity > SIZE_MAX / sizeof(HashSlot)) return -1;
    IntHash next = {calloc(capacity, sizeof(HashSlot)), capacity, 0, 0};
    if (!next.slots) return -1;
    for (size_t i = 0; i < map->capacity; ++i) {
        if (map->slots[i].state != 1) continue;
        int found; size_t at = probe(&next, map->slots[i].key, &found);
        next.slots[at] = map->slots[i]; next.size++; next.used++;
    }
    free(map->slots); *map = next; return 0;
}
int hash_put(IntHash *map, int key, int value) {
    if (!map || !map->capacity) return -1;
    int found; size_t at = probe(map, key, &found);
    if (found) { map->slots[at].value = value; return 0; }
    if (map->used >= map->capacity - map->capacity / 4) {
        size_t capacity = map->capacity;
        if (map->size >= capacity / 2) {
            if (capacity > SIZE_MAX / 2) return -1;
            capacity *= 2;
        }
        if (rebuild(map, capacity)) return -1;
        at = probe(map, key, &found);
    }
    if (at == SIZE_MAX) return -1;
    if (!map->slots[at].state) map->used++;
    map->slots[at] = (HashSlot){key, value, 1}; map->size++; return 0;
}
int hash_get(const IntHash *map, int key, int *value) {
    if (!map || !map->capacity || !value) return -1;
    int found; size_t at = probe(map, key, &found);
    if (!found) return 0;
    *value = map->slots[at].value; return 1;
}
int hash_remove(IntHash *map, int key) {
    if (!map || !map->capacity) return -1;
    int found; size_t at = probe(map, key, &found);
    if (!found) return 0;
    map->slots[at].state = 2; map->size--; return 1;
}
void hash_free(IntHash *map) { if (map) { free(map->slots); *map = (IntHash){0}; } }

int tree_insert(TreeNode **root, int key) {
    if (!root) return -1;
    while (*root) {
        if ((*root)->key == key) return 0;
        root = key < (*root)->key ? &(*root)->left : &(*root)->right;
    }
    TreeNode *node = malloc(sizeof *node);
    if (!node) return -1;
    *node = (TreeNode){key, NULL, NULL}; *root = node; return 1;
}
int tree_contains(const TreeNode *root, int key) {
    while (root) {
        if (root->key == key) return 1;
        root = key < root->key ? root->left : root->right;
    }
    return 0;
}
int tree_remove(TreeNode **root, int key) {
    if (!root) return -1;
    while (*root && (*root)->key != key) root = key < (*root)->key ? &(*root)->left : &(*root)->right;
    if (!*root) return 0;
    TreeNode *old = *root;
    if (!old->left) *root = old->right;
    else if (!old->right) *root = old->left;
    else {
        TreeNode **successor = &old->right;
        while ((*successor)->left) successor = &(*successor)->left;
        TreeNode *node = *successor; old->key = node->key;
        *successor = node->right; old = node;
    }
    free(old); return 1;
}
void tree_free(TreeNode **root) {
    if (!root) return;
    while (*root) {
        TreeNode *node = *root;
        if (node->left) {
            TreeNode *left = node->left;
            node->left = left->right; left->right = node; *root = left;
        } else { *root = node->right; free(node); }
    }
}
