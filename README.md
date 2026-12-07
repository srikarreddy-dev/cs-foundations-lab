# CS Foundations Lab

> This is an AI-assisted portfolio project. Implemented capabilities and planned work are identified separately below.

**A hands-on computer science laboratory in C: data structures, algorithms, and Unix process control.**

This repository keeps foundational work intentionally visible. Each module is small enough to inspect, test, and benchmark, while the mini-shell connects operating-systems concepts to a practical tool.

> **Status:** Initial lab release. The current tested modules are a dynamic integer vector, binary search, merge sort, and a POSIX mini-shell with pipelines and basic redirection.

## Modules

| Module | Concepts | Status |
|---|---|---|
| Dynamic vector | Allocation, capacity growth, overflow checks | Implemented |
| Binary search | Sorted-array search, logarithmic complexity | Implemented |
| Merge sort | Divide and conquer, stable merge | Implemented |
| `cshell` | `fork`, `execvp`, `waitpid`, pipes, `dup2`, redirection, built-ins | Initial implementation |
| Linked list / stack / queue | Pointer ownership and invariants | Planned |
| Trees and graph algorithms | Traversal, shortest paths, complexity | Planned |
| Memory allocator | Free lists, alignment, fragmentation | Planned |

## Build and test

Requires a C11 compiler and POSIX environment for the shell.

```bash
git clone https://github.com/srikarreddy-dev/cs-foundations-lab.git
cd cs-foundations-lab
make all
```

## Run the shell

```bash
./build/cshell
```

Examples:

```text
cshell> printf 'one\\ntwo\\n' | wc -l
2
cshell> echo hello > greeting.txt
cshell> cat < greeting.txt
hello
cshell> echo again >> greeting.txt
cshell> cat greeting.txt
hello
again
cshell> cd /tmp
cshell> exit
```

The shell currently supports simple single/double-quoted tokens, pipelines, input redirection (`<`), output redirection (`>`), append redirection (`>>`), `cd`, and `exit`. It does not implement the full POSIX shell grammar, environment expansion, globbing, command substitution, background jobs, or signal/job control.

## Complexity notes

- Dynamic vector append: amortized O(1), worst-case O(n) on growth.
- Binary search: O(log n) time and O(1) auxiliary space.
- Merge sort: O(n log n) time and O(n) auxiliary memory; stable for equal keys.

## Roadmap

- [x] Dynamic vector with checked growth
- [x] Binary search
- [x] Stable merge sort
- [x] Process execution, pipes, and file redirection shell
- [ ] Linked list, stack, queue, hash table, and binary search tree
- [ ] BFS, DFS, Dijkstra, and topological sort
- [ ] Shell signal handling and background job control
- [ ] Custom memory allocator and fragmentation experiments
- [ ] Benchmark harness with reproducible input distributions

## License

MIT. See [LICENSE](LICENSE).
