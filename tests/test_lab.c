#include "lab.h"
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdalign.h>

static uint32_t rng=42;
static uint32_t random_u32(void){rng ^= rng<<13; rng ^= rng>>17; rng ^= rng<<5;return rng;}
static void linear(void){
    IntList list={0};assert(!list_append(&list,1));assert(!list_append(&list,2));assert(!list_append(&list,1));
    assert(list_remove_first(&list,1)==1);assert(list.head->value==2);assert(list_remove_first(&list,1)==1);
    assert(list.tail==list.head&&list.size==1);assert(list_remove_first(&list,2)==1);
    assert(!list.head&&!list.tail&&!list.size);assert(list_remove_first(&list,7)==0);list_free(&list);
    IntStack stack;int value;assert(!vector_init(&stack,0));assert(stack_pop(&stack,&value)==-1);
    for(int i=0;i<100;i++)assert(!vector_push(&stack,i));
    for(int i=99;i>=0;i--){assert(!stack_pop(&stack,&value));assert(value==i);}vector_free(&stack);
    IntQueue queue;assert(!queue_init(&queue,5));
    for(int i=0;i<5;i++)assert(!queue_push(&queue,i));
    assert(queue_push(&queue,9)==-1);
    for(int i=0;i<3;i++){assert(!queue_pop(&queue,&value));assert(value==i);}
    for(int i=5;i<8;i++)assert(!queue_push(&queue,i));
    for(int i=3;i<8;i++){assert(!queue_pop(&queue,&value));assert(value==i);}
    assert(queue_pop(&queue,&value)==-1);queue_free(&queue);
}
static void hash_tree(void){
    IntHash map;TreeNode *root=NULL;int values[257]={0};unsigned char present[257]={0};
    assert(!hash_init(&map));
    for(int i=0;i<20000;i++){
        int index=(int)(random_u32()%257),key=index-128,value=(int)(random_u32()%100000);
        if(i%3==0){assert(hash_remove(&map,key)==present[index]);assert(tree_remove(&root,key)==present[index]);present[index]=0;}
        else{assert(!hash_put(&map,key,value));assert(tree_insert(&root,key)==!present[index]);present[index]=1;values[index]=value;}
        int actual;assert(hash_get(&map,key,&actual)==present[index]);if(present[index])assert(actual==values[index]);
        assert(tree_contains(root,key)==present[index]);
    }
    size_t count=0;
    for(int i=0;i<257;i++){int actual;count+=present[i];assert(hash_get(&map,i-128,&actual)==present[i]);if(present[i])assert(actual==values[i]);}
    assert(map.size==count);hash_free(&map);tree_free(&root);assert(root==NULL);
    for(int i=0;i<1000;i++)assert(tree_insert(&root,i)==1);
    tree_free(&root);assert(!root);
}
static void graph_tests(void){
    Graph graph;IntVector order;int64_t dist[6];
    assert(!graph_init(&graph,6));assert(!graph_edge(&graph,0,1,4));assert(!graph_edge(&graph,0,2,1));
    assert(!graph_edge(&graph,2,1,1));assert(!graph_edge(&graph,1,3,2));assert(!graph_edge(&graph,2,3,8));
    assert(!graph_edge(&graph,3,4,0));assert(graph_edge(&graph,0,9,1)==-1);assert(graph_edge(&graph,0,1,-1)==-1);
    int bfs[]={0,1,2,3,4};assert(!graph_bfs(&graph,0,&order));assert(order.size==5);assert(!memcmp(order.data,bfs,sizeof bfs));vector_free(&order);
    int dfs[]={0,1,3,4,2};assert(!graph_dfs(&graph,0,&order));assert(order.size==5);assert(!memcmp(order.data,dfs,sizeof dfs));vector_free(&order);
    assert(!graph_dijkstra(&graph,0,dist,6));assert(dist[0]==0&&dist[1]==2&&dist[2]==1&&dist[3]==4&&dist[4]==4&&dist[5]==INT64_MAX);
    assert(!graph_topological(&graph,&order));assert(order.size==6);
    size_t pos[6];for(size_t i=0;i<6;i++)pos[order.data[i]]=i;
    for(size_t u=0;u<6;u++)for(size_t v=0;v<6;v++)if(graph.weights[u*6+v]>=0)assert(pos[u]<pos[v]);
    vector_free(&order);assert(!graph_edge(&graph,4,0,1));assert(graph_topological(&graph,&order)==1);assert(!order.data);graph_free(&graph);
    /* Cross-check Dijkstra against Bellman-Ford on seeded nonnegative random graphs. */
    for(int run=0;run<40;run++){
        assert(!graph_init(&graph,20));int64_t ref[20],actual[20];
        for(size_t u=0;u<20;u++)for(size_t v=0;v<20;v++)if(random_u32()%5==0)assert(!graph_edge(&graph,u,v,(int)(random_u32()%30)));
        for(size_t i=0;i<20;i++)ref[i]=INT64_MAX;
        ref[0]=0;
        for(int pass=0;pass<19;pass++)for(size_t u=0;u<20;u++)for(size_t v=0;v<20;v++){
            int w=graph.weights[u*20+v];
            if(w>=0&&ref[u]!=INT64_MAX&&ref[u]+w<ref[v])ref[v]=ref[u]+w;
        }
        assert(!graph_dijkstra(&graph,0,actual,20));assert(!memcmp(ref,actual,sizeof ref));graph_free(&graph);
    }
}
static void arena_tests(void){
    Arena arena;assert(!arena_init(&arena,65536));
    ArenaStats initial=arena_stats(&arena);void *a=arena_alloc(&arena,1),*b=arena_alloc(&arena,100),*c=arena_alloc(&arena,500);
    assert(a&&b&&c);assert((uintptr_t)a%alignof(max_align_t)==0);assert(arena_release(&arena,(char *)b+1)==-1);
    assert(!arena_release(&arena,b));assert(arena_release(&arena,b)==-1);assert(arena_stats(&arena).blocks==4);
    assert(!arena_release(&arena,a));assert(!arena_release(&arena,c));assert(arena_stats(&arena).blocks==1);
    assert(arena_stats(&arena).free_bytes==initial.free_bytes);assert(!arena_alloc(&arena,SIZE_MAX));
    void *slots[128]={0};size_t sizes[128]={0};
    for(int i=0;i<10000;i++){
        size_t slot=random_u32()%128;
        if(slots[slot]){
            unsigned char *p=slots[slot];
            for(size_t j=0;j<sizes[slot];j++)assert(p[j]==(unsigned char)slot);
            assert(!arena_release(&arena,p));slots[slot]=NULL;
        }else{
            sizes[slot]=1+random_u32()%1024;slots[slot]=arena_alloc(&arena,sizes[slot]);
            if(slots[slot]){assert((uintptr_t)slots[slot]%alignof(max_align_t)==0);memset(slots[slot],(int)slot,sizes[slot]);}
        }
    }
    for(size_t i=0;i<128;i++)if(slots[i])assert(!arena_release(&arena,slots[i]));
    assert(arena_stats(&arena).blocks==1);assert(arena_stats(&arena).free_bytes==initial.free_bytes);arena_destroy(&arena);
}
int main(void){linear();hash_tree();graph_tests();arena_tests();puts("PASS: linear structures, 20k hash/BST operations, graph reference checks, 10k arena operations");return 0;}
