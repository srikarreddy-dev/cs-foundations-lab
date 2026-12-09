#include "lab.h"
#include <stdlib.h>
#define MAX_VERTICES 512
int graph_init(Graph *graph, size_t vertices) {
    if (!graph) return -1;
    *graph = (Graph){0};
    if (!vertices || vertices > MAX_VERTICES) return -1;
    graph->weights = malloc(vertices * vertices * sizeof(int));
    if (!graph->weights) return -1;
    graph->n = vertices;
    for (size_t i = 0; i < vertices * vertices; ++i) graph->weights[i] = -1;
    return 0;
}
int graph_edge(Graph *graph, size_t from, size_t to, int weight) {
    if (!graph || from >= graph->n || to >= graph->n || weight < 0) return -1;
    graph->weights[from * graph->n + to] = weight; return 0;
}
void graph_free(Graph *graph) { if (graph) { free(graph->weights); *graph = (Graph){0}; } }
static int valid(const Graph *g, size_t start) { return g && g->weights && start < g->n; }
int graph_bfs(const Graph *g, size_t start, IntVector *order) {
    if (!valid(g, start) || !order) return -1;
    IntQueue q; unsigned char visited[MAX_VERTICES] = {0};
    if (queue_init(&q, g->n)) return -1;
    if (vector_init(order, g->n)) { queue_free(&q); return -1; }
    visited[start] = 1; queue_push(&q, (int)start);
    int vertex;
    while (!queue_pop(&q, &vertex)) {
        if (vector_push(order, vertex)) { vector_free(order); queue_free(&q); return -1; }
        for (size_t v = 0; v < g->n; ++v) {
            if (!visited[v] && g->weights[(size_t)vertex * g->n + v] >= 0) {
                visited[v] = 1; queue_push(&q, (int)v);
            }
        }
    }
    queue_free(&q); return 0;
}
int graph_dfs(const Graph *g, size_t start, IntVector *order) {
    if (!valid(g, start) || !order) return -1;
    unsigned char seen[MAX_VERTICES] = {0};
    size_t stack[MAX_VERTICES], cursor[MAX_VERTICES] = {0}, depth = 1;
    if (vector_init(order, g->n)) return -1;
    stack[0] = start; seen[start] = 1; vector_push(order, (int)start);
    while (depth) {
        size_t u = stack[depth - 1], v = cursor[depth - 1];
        while (v < g->n && (seen[v] || g->weights[u * g->n + v] < 0)) v++;
        if (v == g->n) { depth--; continue; }
        cursor[depth - 1] = v + 1; seen[v] = 1;
        stack[depth] = v; cursor[depth] = 0; depth++;
        if (vector_push(order, (int)v)) { vector_free(order); return -1; }
    }
    return 0;
}
int graph_dijkstra(const Graph *g, size_t start, int64_t *distance, size_t length) {
    if (!valid(g, start) || !distance || length < g->n) return -1;
    unsigned char used[MAX_VERTICES] = {0};
    for (size_t v = 0; v < g->n; ++v) distance[v] = INT64_MAX;
    distance[start] = 0;
    for (size_t i = 0; i < g->n; ++i) {
        size_t u = g->n;
        for (size_t v = 0; v < g->n; ++v)
            if (!used[v] && (u == g->n || distance[v] < distance[u])) u = v;
        if (u == g->n || distance[u] == INT64_MAX) break;
        used[u] = 1;
        for (size_t v = 0; v < g->n; ++v) {
            int w = g->weights[u * g->n + v];
            if (w >= 0 && distance[u] <= INT64_MAX - w && distance[u] + w < distance[v])
                distance[v] = distance[u] + w;
        }
    }
    return 0;
}
int graph_topological(const Graph *g, IntVector *order) {
    if (!valid(g, 0) || !order) return -1;
    size_t indegree[MAX_VERTICES] = {0}; IntQueue q;
    for (size_t u = 0; u < g->n; ++u)
        for (size_t v = 0; v < g->n; ++v)
            if (g->weights[u * g->n + v] >= 0) indegree[v]++;
    if (queue_init(&q, g->n)) return -1;
    if (vector_init(order, g->n)) { queue_free(&q); return -1; }
    for (size_t v = 0; v < g->n; ++v) if (!indegree[v]) queue_push(&q, (int)v);
    int vertex;
    while (!queue_pop(&q, &vertex)) {
        if (vector_push(order, vertex)) { vector_free(order); queue_free(&q); return -1; }
        for (size_t v = 0; v < g->n; ++v)
            if (g->weights[(size_t)vertex * g->n + v] >= 0 && --indegree[v] == 0)
                queue_push(&q, (int)v);
    }
    queue_free(&q);
    if (order->size != g->n) { vector_free(order); return 1; }
    return 0;
}
