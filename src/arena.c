#include "lab.h"
#include <stdlib.h>
#include <stdalign.h>

struct ArenaBlock { size_t size; int free; ArenaBlock *next; };
static size_t alignment(void) { return alignof(max_align_t); }
static size_t aligned(size_t bytes) {
    size_t a = alignment();
    if (bytes > SIZE_MAX - (a - 1)) return 0;
    return ((bytes + a - 1) / a) * a;
}
static size_t header_size(void) { return aligned(sizeof(ArenaBlock)); }
static unsigned char *payload(ArenaBlock *block) { return (unsigned char *)block + header_size(); }
int arena_init(Arena *arena, size_t bytes) {
    if (!arena) return -1;
    *arena = (Arena){0};
    size_t capacity = bytes - bytes % alignment(), header = header_size();
    if (capacity < header + alignment()) return -1;
    void *memory = malloc(capacity);
    if (!memory) return -1;
    ArenaBlock *block = memory;
    *block = (ArenaBlock){capacity - header, 1, NULL};
    *arena = (Arena){memory, capacity, block}; return 0;
}
void *arena_alloc(Arena *arena, size_t bytes) {
    if (!arena || !bytes) return NULL;
    size_t need = aligned(bytes), header = header_size();
    if (!need) return NULL;
    for (ArenaBlock *block = arena->first; block; block = block->next) {
        if (!block->free || block->size < need) continue;
        if (block->size - need >= header + alignment()) {
            ArenaBlock *next = (void *)(payload(block) + need);
            *next = (ArenaBlock){block->size - need - header, 1, block->next};
            block->size = need; block->next = next;
        }
        block->free = 0; return payload(block);
    }
    return NULL;
}
int arena_release(Arena *arena, void *pointer) {
    if (!arena || !pointer) return -1;
    ArenaBlock *previous = NULL, *block = arena->first;
    while (block && (void *)payload(block) != pointer) { previous = block; block = block->next; }
    if (!block || block->free) return -1;
    block->free = 1;
    if (block->next && block->next->free) {
        block->size += header_size() + block->next->size; block->next = block->next->next;
    }
    if (previous && previous->free) {
        previous->size += header_size() + block->size; previous->next = block->next;
    }
    return 0;
}
ArenaStats arena_stats(const Arena *arena) {
    ArenaStats stats = {0};
    if (!arena) return stats;
    for (ArenaBlock *block = arena->first; block; block = block->next) {
        stats.blocks++;
        if (block->free) {
            stats.free_bytes += block->size;
            if (block->size > stats.largest_free) stats.largest_free = block->size;
        } else stats.allocated += block->size;
    }
    return stats;
}
void arena_destroy(Arena *arena) { if (arena) { free(arena->memory); *arena = (Arena){0}; } }
