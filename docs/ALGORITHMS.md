# Algorithms

All four algorithms live in `cpp/` and are the only place a search is computed. The frontend replays their traces.

## Movement and cost model

| Rule | Definition |
|---|---|
| Cell encoding | One byte per cell: `0` = wall, `1..255` = cost of **entering** the cell. |
| Step cost | `step(u,v) × weight(v)`; `step` is `1` orthogonal, `√2` diagonal. Costs are `double`. |
| Diagonals | Optional. No corner cutting: a diagonal move needs both orthogonal cells it passes to be open. |
| Neighbour order | Fixed: N, E, S, W, NE, SE, SW, NW. Traces are deterministic. |
| Minimum weight | 1. Heuristics measure unit-cost distance and stay admissible only because no move costs less than its geometric length. |

## Metric definitions

The words "visited", "explored" and "generated" are used inconsistently in the literature, so each is pinned here.

| UI label | Field | Definition |
|---|---|---|
| Expanded ("visited") | `expanded` | Unique nodes removed from the frontier and processed. Drives the animation. |
| Discovered ("explored") | `discovered` | Unique nodes ever added to the frontier. |
| Generated | `generated` | Total frontier insertions, including lazy-deletion duplicates. |
| Edges examined | `edgesExamined` | Valid successors enumerated during expansions. |
| Max frontier | `maxFrontier` | Peak container size. Stale heap entries are included because they occupy memory. |
| Queue ops | `generated + frontierPops` | Pushes plus pops (heap, queue or stack depending on the algorithm). |
| Stale pops | `stalePops` | Pops discarded because the node was already closed. |
| Moves / cost | `moves`, `cost` | Edges in the path; sum of step costs (recomputed independently in the tests). |
| Search memory | `peakSearchBytes` | See `BENCHMARKING.md`. |

All algorithms test the goal **when a node is expanded**, not when it is generated. For BFS, testing at generation is a valid optimization, but it would make expansion counts incomparable across algorithms.

## Dijkstra

Best-first search with `f = g`. A priority queue always yields the cheapest unexpanded node. Because costs are non-negative, when the destination is popped no cheaper route can still be hiding in the frontier, so its `g` is optimal.

`std::priority_queue` has no decrease-key, so improved nodes are pushed again and stale entries are skipped when popped (lazy deletion). That is `O(E log E)`; on a grid `E ≤ 8V`, so it equals `O(V log V)`.

**Optimal:** always (non-negative weights), with or without diagonals.

## A*

The same best-first core as Dijkstra with `f = g + w·h`. Dijkstra is literally the instantiation with `h ≡ 0`, which the compiler erases.

| Heuristic | 4-directional | 8-directional |
|---|---|---|
| Manhattan | admissible, exact on open unit grids | **not admissible** (counts a diagonal step as 2, true cost √2) |
| Euclidean | admissible, loose | admissible, loose |
| Octile | admissible, looser than Manhattan | admissible, exact on open unit grids |

Admissible heuristics here are also consistent, so closed nodes never need reopening. The engine returns `optimalityGuaranteed = (w == 1 && admissible)`, and the UI displays that flag instead of deciding on its own. With `w > 1` (weighted A*) and a consistent base heuristic, the cost is at most `w ×` optimal; the tests check this bound.

**Tie-breaking.** Equal `f` prefers larger `g`, then earlier insertion. This single rule turns A*'s expansion count on an open 4-connected grid from "the whole rectangle" into "the path only" (asserted in `test_astar.cpp`).

## BFS

FIFO queue; nodes are marked when enqueued, so each enters once and expansion order is the ring order. BFS minimizes the **number of moves**. That equals minimum cost only when every step costs the same, so `optimalityGuaranteed` is true only with no diagonals (`√2` vs `1`) and uniform weights. On weighted terrain BFS visibly returns an expensive path.

## DFS

Iterative with an explicit stack. Recursive DFS needs depth up to `V` (65,536 on the largest visualized grid), which overflows Emscripten's small default stack. Neighbours are pushed in reverse and nodes are marked on pop, so the expansion order matches the recursive definition (verified against a reference recursion in the tests). DFS finds *a* path if one exists and never claims it is short.

## Complexity

| Algorithm | Time | Space | Optimal cost? |
|---|---|---|---|
| Dijkstra | `O(E log V)` | `O(V)` | yes |
| A* | `O(E log V)` worst case, often far fewer expansions | `O(V)` | iff admissible and `w = 1` |
| BFS | `O(V + E)` | `O(V)` | only for uniform step cost |
| DFS | `O(V + E)` | `O(V)` | no |

Every search also pays `O(V)` to initialize its per-node arrays, even if the destination is adjacent to the start. On tiny searches over large grids that setup dominates; generation-stamped arrays would remove it (noted under future work).

## Why two algorithms expand different numbers of nodes

1. **Heuristic tightness:** a tighter admissible heuristic prunes more.
2. **Tie-breaking:** on plateaus of equal `f`, the rule decides how much of the plateau is explored.
3. **Goal-test timing:** testing on generation vs expansion changes counts by up to a frontier ring.
4. **Algorithm class:** BFS and Dijkstra explore everything cheaper than the goal; DFS explores wherever its neighbour order leads.
