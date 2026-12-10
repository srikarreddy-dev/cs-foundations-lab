# CS Foundations Lab

[Product guide and edition roadmap](docs/product-guide.md) — usage, limits and planned commercial tiers.

[![CI](https://github.com/srikarreddy-dev/cs-foundations-lab/actions/workflows/ci.yml/badge.svg)](https://github.com/srikarreddy-dev/cs-foundations-lab/actions/workflows/ci.yml)

**A C11 systems and algorithms laboratory: data structures, graphs, memory allocation, and a POSIX educational shell.**

AI-assisted portfolio project. Version 1.0.0 defines a documented educational scope rather than a production shell or memory allocator.

## Build and demonstrate

Requires a C11 compiler, Make, POSIX/Linux environment and Python 3 for shell integration tests.

    make all
    make sanitize CC=clang
    make bench
    ./build/cshell

## Implemented modules

| Module | Concepts |
|---|---|
| Vector, stack | Checked capacity growth, amortized append, LIFO |
| Linked list, queue | Ownership, head/tail invariants, ring-buffer wraparound |
| Hash map | Open addressing, tombstones, rehashing |
| Binary search tree | Insert, lookup, deletion, iterative teardown |
| Binary search and merge sort | Logarithmic lookup, divide and conquer |
| Graph algorithms | BFS, iterative DFS, Dijkstra, topological ordering and cycle detection |
| Arena allocator | Aligned first-fit, split/coalesce, fragmentation statistics |
| Mini-shell | Quoting, pipes, redirection, process groups, background jobs and foreground terminal handoff |

## Shell example

    printf 'one\ntwo\n' | wc -l
    echo hello > greeting.txt
    echo again >> greeting.txt
    cat < greeting.txt
    sleep 30 &
    jobs
    fg %1
    exit

Job numbers depend on previous commands. Use jobs to find the active ID. Interactive terminal Ctrl-Z stops a foreground group, bg %N continues it in the background, fg %N resumes it in the foreground, and Ctrl-C interrupts the foreground group. wait waits for running tracked jobs (stopped jobs are not resumed). On exit, remaining tracked child groups are killed and reaped.

## Verification

- Existing vector/search/sort tests.
- 20,000 seeded hash/BST operations compared to a reference array.
- BFS/DFS fixtures, cycle detection, and Dijkstra cross-checked against Bellman-Ford on seeded graphs.
- 10,000 seeded arena allocation/release operations with payload checks.
- Scripted shell pipeline/redirection and actual PTY stop/resume/interrupt integration tests.
- GCC and Clang CI, strict warnings, AddressSanitizer and UndefinedBehaviorSanitizer.
- Benchmark JSON artifacts, with compiler and OS recorded in workflow logs.

## Complexity and constraints

Vector append amortized O(1); stack push/pop amortized O(1); queue push/pop O(1); linked-list append O(1), removal O(n); hash expected O(1) with adversarial worst-case O(n); unbalanced BST operations O(h); binary search O(log n); merge sort O(n log n), O(n) auxiliary memory. Adjacency-matrix graph algorithms use O(V²) time and O(V²) storage. First-fit arena scans blocks in O(b) time, and release searches for the allocation before coalescing.

See [module contracts](docs/contracts.md), [engineering case study](docs/case-study.md) and [changelog](CHANGELOG.md).

The shell is not a full POSIX grammar: no expansions, globbing, command substitution, logical operators, scripting grammar or complete terminal-mode preservation for stopped jobs. The allocator is single-threaded, fixed-size, and not a drop-in malloc replacement. The graph is limited to 512 vertices. No production performance or security guarantees.

MIT license.
