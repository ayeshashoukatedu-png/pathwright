# Architecture decision records

Short records of *why*, written in your own words. Writing them is the fastest way to check you can defend the design.
Copy `0000-template.md`, number it, and fill it in. Suggested first set (each maps to a decision in `ARCHITECTURE.md` or `ALGORITHMS.md`):

1. Dijkstra as A* with a zero heuristic
2. Lazy deletion instead of decrease-key
3. Recorder policy for traced and untraced runs
4. Trace replay instead of live stepping
5. Cost model: entering cost, `√2` diagonals, no corner cutting
6. Goal test on expansion for every algorithm
7. Engine in a Web Worker with stateless calls
8. Canvas rendering instead of DOM cells
9. Honest memory metric (counting resource, stated scope)
