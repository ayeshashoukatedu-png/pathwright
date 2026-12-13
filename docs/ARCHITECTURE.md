# Architecture

```
 Main thread (vanilla JS)                         Web Worker                    WebAssembly
┌──────────────────────────────┐   request      ┌──────────────┐  Embind     ┌──────────────────────────┐
│ Grid editor · Controls       │ ─────────────▶ │ engine.worker│ ──────────▶ │ Engine (WasmBindings.cpp)│
│ GridModel (Uint8Array)       │   Uint8Array   └──────────────┘  typed      │   │                      │
│ Timeline + Player (replay)   │ ◀───────────── (transferred)       memory    │   ▼                      │
│ Canvas renderer · Race · SVG │   result: events, path, stats     views     │ pathcore (C++20 library) │
└──────────────────────────────┘                                              │ Grid · GridGraph · algos │
                                                                              │ Recorder · Benchmark     │
                                                                              └──────────────────────────┘
```

## Layers and dependency direction

1. **`pathcore`** (`cpp/include/pathcore`, `cpp/src`): pure C++20, no Emscripten headers. Builds natively for tests, sanitizers and the benchmark CLI, and unchanged to WebAssembly.
2. **Bindings** (`cpp/bindings/WasmBindings.cpp`): the only file that includes Emscripten. A small `Engine` class exposed through Embind.
3. **Web** (`web/`): a worker that hosts the module, plus UI modules. The main thread never runs search code.

## Key decisions

| Decision | Why |
|---|---|
| Dense node IDs, neighbours computed on the fly | Flat arrays are cache-friendly and cheap to reset. No adjacency lists on a grid. |
| Dijkstra = A* with `h ≡ 0` (one template) | Removes duplicated logic and makes their comparison exact. |
| Recorder as a template parameter | Traced runs (animation) and untraced runs (timing) share one implementation; `NullRecorder` compiles away. |
| Virtual interface only at the boundary | `SearchAlgorithm::search` is one virtual call per search, never per node. Validation lives in one non-virtual method. |
| Stateless engine calls | The grid (≤ 64 KB at the cap) is copied in on every run, so JS and C++ can never drift out of sync. |
| Trace replay, not live stepping | Pause, speed, step forward/back and scrubbing become pure presentation. No call per step. |
| Engine in a Web Worker | Benchmarks never freeze the UI; the API is async from day one. |
| Canvas 2D, dirty-cell redraw | 65,536 DOM nodes (4× in Race Mode) cannot animate. Keyboard and screen-reader access are rebuilt explicitly. |
| Hand-written SVG charts | Three or four chart types do not justify a dependency; themable through CSS variables. |
| No pthreads | No `SharedArrayBuffer`, so no cross-origin-isolation headers; deploys as plain static files. |
| Errors as status codes | Emscripten disables exception catching by default; validation is centralized and returns `ErrorCode`. |
| Own PRNG | `std::uniform_int_distribution` output differs between libstdc++ and libc++, so seeds would not reproduce between native and browser. |

## Wire format

Request (main → worker), one message per action: `{ id, type, rows, cols, cells: Uint8Array, start, goal, options, algorithms }`.
Reply: `{ id, ok, payload | error, workerMs }`.

Cells: `0` wall, `1..255` weight. Per traced run the engine returns:

| Field | Type | Meaning |
|---|---|---|
| `events` | `Uint32Array` | `(node << 2) \| type`; type 0 = discover, 1 = expand |
| `frontierSizes` | `Uint32Array` | frontier size after each expansion (live statistics) |
| `path` | `Int32Array` | node IDs from start to destination |
| `summary` | object | status, cost, moves, `optimalityGuaranteed`, stats |

`typed_memory_view` gives JavaScript a view directly over C++ storage. Growing WASM memory detaches views, so the worker `.slice()`s each result immediately; that copy is also what lets the buffers be transferred to the main thread.

## Replay model

A *step* is one expansion plus the discoveries it caused. After the final expansion, each further step reveals one path cell. `Timeline` indexes where each expansion sits in the event stream; `Player` applies events incrementally going forward and rebuilds from the start going backward (milliseconds at the 256 × 256 cap, so no snapshots are stored). Live statistics are read from engine output at the cursor; nothing is recomputed.

## Race Mode

One traced run per algorithm, four players on one clock. Two explicitly labeled modes: *equal steps* (finishing order = expansion count) and *measured engine time* (each lane's duration is proportional to its benchmarked median). Animation speed is never presented as a benchmark. The verdict refuses to name a fastest algorithm when interquartile ranges overlap.

## Limits

Visualized runs are capped at 256 × 256 cells (a full trace is a few MB). Engine grids go to 4096 × 4096 for the native benchmark CLI, which records no trace.
