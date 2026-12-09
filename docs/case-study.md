# Engineering case study

This AI-assisted lab connects abstract CS concepts to working C code and observable operating-system behavior.

Demonstrate the ring queue wrapping around, then explain why tombstones preserve a hash probe chain and why an unbalanced tree can degrade to a linked list. Compare Dijkstra against the Bellman-Ford reference test; explain why nonnegative edges and adjacency-matrix representation matter.

Run the seeded allocator workload and compare largest free block versus total free memory before/after coalescing. Explain alignment, metadata overhead and external fragmentation. Run the shell in an actual terminal; create a pipeline, redirect a file, stop a foreground sleep, resume it in the background and interrupt it after fg. Explain fork/exec, descriptor ownership, process groups, terminal foreground control and waitpid.

Run make all and make sanitize CC=clang before presenting the project. Discuss the documented limitations honestly. The lab is a learning artifact, not proof of professional C systems experience.
