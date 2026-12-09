#define _POSIX_C_SOURCE 200809L
#include "lab.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
#include <inttypes.h>
static uint32_t rng=42;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double now(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))abort();return t.tv_sec*1000.0+t.tv_nsec/1000000.0;}
int main(void){
    const int n=100000;
    int *data=malloc((size_t)n*sizeof(int));assert(data);
    for(int i=0;i<n;i++)data[i]=(int)(next()%1000000);
    double start=now();merge_sort_int(data,n);double random_sort=now()-start;
    for(int i=1;i<n;i++)assert(data[i-1]<=data[i]);
    start=now();merge_sort_int(data,n);double sorted_sort=now()-start;
    for(int i=0;i<n;i++)data[i]=n-i;
    start=now();merge_sort_int(data,n);double reverse_sort=now()-start;
    for(int i=0;i<n;i++)assert(data[i]==i+1);
    start=now();for(int i=1;i<=n;i++)assert(binary_search_int(data,n,i)==i-1);double search=now()-start;free(data);
    IntHash map;assert(!hash_init(&map));start=now();for(int i=0;i<n;i++)assert(!hash_put(&map,i,i*2));double hash_insert=now()-start;
    int value;start=now();for(int i=0;i<n;i++){assert(hash_get(&map,i,&value)==1);assert(value==i*2);}double hash_lookup=now()-start;hash_free(&map);
    Arena arena;assert(!arena_init(&arena,1024*1024));void *slots[1000];
    start=now();for(int i=0;i<1000;i++){slots[i]=arena_alloc(&arena,128+next()%256);assert(slots[i]);}double alloc=now()-start;
    for(int i=0;i<1000;i+=2)assert(!arena_release(&arena,slots[i]));
    ArenaStats fragmented=arena_stats(&arena);
    for(int i=1;i<1000;i+=2)assert(!arena_release(&arena,slots[i]));
    ArenaStats coalesced=arena_stats(&arena);assert(coalesced.blocks==1);arena_destroy(&arena);
    printf("{\"seed\":42,\"items\":%d,\"random_sort_ms\":%.3f,\"sorted_sort_ms\":%.3f,\"reverse_sort_ms\":%.3f,\"binary_search_ms\":%.3f,\"hash_insert_ms\":%.3f,\"hash_lookup_ms\":%.3f,\"arena_allocations\":1000,\"arena_alloc_ms\":%.3f,\"fragmented_free_bytes\":%zu,\"fragmented_largest_free\":%zu,\"coalesced_free_bytes\":%zu,\"coalesced_blocks\":%zu,\"verified\":true}\n",
        n,random_sort,sorted_sort,reverse_sort,search,hash_insert,hash_lookup,alloc,fragmented.free_bytes,fragmented.largest_free,coalesced.free_bytes,coalesced.blocks);
    return 0;
}
