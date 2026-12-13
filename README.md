# Pathwright

An interactive graph and pathfinding visualizer. **Dijkstra, A\*, BFS and DFS are implemented in C++20, compiled to WebAssembly with Emscripten, and driven from a vanilla JavaScript UI.** JavaScript never computes a search: it edits the grid, sends it to the engine, and replays the trace the engine returns.

## Features

- Editable grid up to 256 × 256: walls, weighted cells, movable start and destination, optional diagonal movement, drag-to-draw with keyboard alternative.
- Seeded generators in the engine: a perfect maze (recursive backtracker) and random obstacles with optional weights. Same seed, same grid, in the browser and natively.
- Replayable visualization: frontier, expanded cells and final path; adjustable speed, pause/resume, **step forward and back**, and scrubbing.
- **Race Mode**: all four algorithms on one grid in a 2 × 2 view, either by equal expansion steps or scaled by measured engine time, with an honest verdict.
- Benchmark dashboard: compute time (median and IQR), expanded, discovered and generated nodes, edges examined, max frontier, queue operations, path length, path cost and search memory, as a table and SVG charts.
- The engine reports whether the returned cost is *guaranteed* minimal for the chosen configuration (for example Manhattan with diagonals is not).
- Dark and light themes, reduced-motion support, colour-independent markers.

## Technology

| Layer | Technology |
|---|---|
| Algorithm engine | C++20, STL, `std::pmr` |
| Browser bridge | Emscripten + Embind, typed-array views over linear memory |
| UI | HTML5, CSS3, vanilla JavaScript (ES modules), Canvas 2D, hand-written SVG charts |
| Tests | GoogleTest (C++), `node:test` (JS) |
| Build | CMake presets, Ninja |
| CI/CD | GitHub Actions, GitHub Pages |

No runtime dependencies beyond the Emscripten toolchain.

## Repository layout

```
cpp/include/pathcore/   engine headers (Grid, GridGraph, Algorithm, Heuristics, Recorder, Benchmark, ...)
cpp/src/                implementations
cpp/bindings/           WasmBindings.cpp: the only file that knows about Emscripten
cpp/tools/              native benchmark CLI
tests/                  GoogleTest suite, Bellman-Ford oracle, fixtures
web/                    index.html, css/, js/ (engine worker, model, renderer, playback, race, charts, ui), tests/
docs/                   ARCHITECTURE.md, ALGORITHMS.md, BENCHMARKING.md, decisions/
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the data flow and decisions, [docs/ALGORITHMS.md](docs/ALGORITHMS.md) for the algorithms, cost model, metric definitions and heuristic admissibility, and [docs/BENCHMARKING.md](docs/BENCHMARKING.md) for the measurement methodology.

## Algorithms at a glance

| Algorithm | Time | Space | Optimal cost? |
|---|---|---|---|
| Dijkstra | `O(E log V)` | `O(V)` | yes |
| A* | `O(E log V)`, usually far fewer expansions | `O(V)` | iff the heuristic is admissible and weight = 1 |
| BFS | `O(V + E)` | `O(V)` | fewest *moves*; cheapest only for uniform step cost |
| DFS | `O(V + E)` | `O(V)` | no |

Cost model: entering a cell costs `step × weight` (step 1 orthogonal, √2 diagonal); diagonal moves cannot cut corners.

## Build and test

Requirements: CMake ≥ 3.21, Ninja, a C++20 compiler (GCC 11+/Clang 14+), Node 20+. GoogleTest is fetched automatically.

```bash
# Native build and C++ tests
cmake --preset native-debug && cmake --build --preset native-debug
ctest --test-dir build/native-debug --output-on-failure

# Same suite under AddressSanitizer + UBSan
cmake --preset native-asan && cmake --build --preset native-asan
ctest --test-dir build/native-asan --output-on-failure

# JavaScript tests (no dependencies)
npm run test:web

# Native benchmark: rows cols wallDensity seed diagonal(0|1)
cmake --preset native-release && cmake --build --preset native-release
./build/native-release/pathcore_bench 256 256 0.2 7 1
```

## WebAssembly build

Install and activate [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) (CI uses 3.1.74), then:

```bash
source /path/to/emsdk/emsdk_env.sh            # sets EMSDK
cmake --preset wasm-release
cmake --build --preset wasm-release           # writes web/engine/pathcore.js and pathcore.wasm
npm run serve                                 # http://localhost:8080
```

Serve over HTTP, not `file://`; `.wasm` must be served as `application/wasm`. To run the C++ suite compiled to WebAssembly under Node: `cmake --preset wasm-tests && cmake --build --preset wasm-tests && node build/wasm-tests/pathcore_tests.js`.

## Deployment

`.github/workflows/ci.yml` builds, tests (native, sanitizers, WASM-under-Node, JS) and deploys `web/` to GitHub Pages. There is no pthread or `SharedArrayBuffer` use, so no special response headers are required.

## Testing approach

- Scenario tests for every algorithm: empty grid, blocked and unreachable, start = destination, invalid and wall endpoints, weighted terrain, multiple equal-cost paths, 512 × 512 grids, a 300 × 300 serpentine that would overflow a recursive DFS.
- **Differential tests**: 3,000 seeded random configurations compared with an independent Bellman-Ford oracle. Dijkstra and admissible A* must match the optimum, BFS must match fewest moves, weighted A* must respect its bound, and no algorithm may ever beat the optimum. Inadmissible results are counted and reported.
- Determinism: traced and untraced runs agree; repeated traces are identical; seeded generators are pinned.
- Expansion order is checked against a textbook recursive DFS and against Dijkstra/BFS distance ordering.

## Performance notes

Compute time is measured inside the engine on untraced runs, with warm-up, batching to beat timer coarseness, interleaved sampling and a median/IQR summary. Animation time is never included. Memory is the peak of the search's own containers, with its scope stated in the UI. Details in `docs/BENCHMARKING.md`.

## Screenshots

Add captures after the first WebAssembly build (single run, Race Mode, benchmark dashboard) under `docs/screenshots/` and link them here.

## Future improvements

- Generation-stamped per-node arrays so tiny searches on large grids skip the `O(V)` setup.
- Bidirectional search, Jump Point Search and ARA* behind the same `SearchAlgorithm` interface.
- A general `Graph` concept for non-grid inputs such as road networks.
- Cells-expanded-by-A*-but-not-Dijkstra overlay in Race Mode.
- Browser end-to-end tests (Playwright) and a performance-regression gate on the native benchmark.
- Export and share a grid plus seed through the URL hash.
