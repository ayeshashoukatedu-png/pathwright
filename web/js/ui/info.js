// Static teaching content for the right sidebar. Optimality claims shown next to live results come
// from the engine (optimalityGuaranteed); this file only explains the algorithms.
export const ALGORITHM_INFO = {
  dijkstra: {
    summary: 'Expands the cheapest unexplored cell first using a priority queue, so the first time it expands the destination, no cheaper route can exist.',
    guarantee: 'Optimal path cost on any non-negative weights, with or without diagonals.',
    time: 'O(E log V)', space: 'O(V)',
    note: 'Explores in all directions, because nothing tells it where the destination is.',
  },
  astar: {
    summary: 'Dijkstra plus a heuristic estimate of the remaining distance. Cells that point toward the destination are expanded first.',
    guarantee: 'Optimal when the heuristic never overestimates. Manhattan with diagonals does overestimate; Octile is exact there.',
    time: 'O(E log V), usually far fewer expansions than Dijkstra', space: 'O(V)',
    note: 'A heuristic weight above 1 searches faster but may return a longer path.',
  },
  bfs: {
    summary: 'Explores in rings of equal move count using a FIFO queue.',
    guarantee: 'Fewest moves. That is also the cheapest path only when every step costs the same: no weights, no diagonals.',
    time: 'O(V + E)', space: 'O(V)',
    note: 'Ignores weights, so on weighted terrain its path can cost much more than Dijkstra’s.',
  },
  dfs: {
    summary: 'Follows one branch as deep as it can before backing up, using a stack.',
    guarantee: 'None. It finds a path if one exists, usually a long one. Neighbour order decides what it finds.',
    time: 'O(V + E)', space: 'O(V)',
    note: 'Useful for reachability and maze generation, not for shortest routes.',
  },
};
