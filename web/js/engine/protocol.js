// Shared constants and decoding helpers for the engine's wire format.
// Must stay in sync with cpp/include/pathcore/{Types,Recorder}.h.

export const ALGORITHMS = [
  { id: 0, key: 'dijkstra', name: 'Dijkstra' },
  { id: 1, key: 'astar', name: 'A*' },
  { id: 2, key: 'bfs', name: 'BFS' },
  { id: 3, key: 'dfs', name: 'DFS' },
];

export const HEURISTICS = [
  { id: 0, key: 'manhattan', name: 'Manhattan' },
  { id: 1, key: 'euclidean', name: 'Euclidean' },
  { id: 2, key: 'octile', name: 'Octile' },
];

export const WALL = 0;
export const DEFAULT_WEIGHT = 1;
export const MAX_TRACED_CELLS = 256 * 256;
export const MAX_TRACED_DIMENSION = 256;

export const EVENT_DISCOVER = 0;
export const EVENT_EXPAND = 1;

export const eventType = (packed) => packed & 3;
export const eventNode = (packed) => packed >>> 2;

export const algorithmById = (id) => ALGORITHMS.find((a) => a.id === id);

/** Heuristic admissibility; mirrors pathcore::isAdmissible so the UI can explain, not decide. */
export function describeHeuristic(heuristicId, diagonal, weight) {
  if (weight > 1) return `Weighted A* (w = ${weight}): result is within ${weight}x of optimal.`;
  if (heuristicId === 0 && diagonal) return 'Manhattan overestimates diagonal moves: optimality is not guaranteed.';
  return 'Admissible heuristic: A* returns an optimal path.';
}
