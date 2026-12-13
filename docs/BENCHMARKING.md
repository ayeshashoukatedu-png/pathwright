# Benchmark methodology

## What is measured, and where

| Quantity | Where | Clock |
|---|---|---|
| Algorithm compute time | C++, inside the worker, **untraced** runs only | `std::chrono::steady_clock` (maps to `performance.now()` under Emscripten) |
| Engine round trip | JavaScript: request sent → reply received (includes a traced run and message transfer) | `performance.now()` |
| Animation | Main thread playback | `requestAnimationFrame` |

Only the first appears in comparisons. The round trip is shown separately for transparency, and animation time is never mixed in.

## Procedure (`cpp/src/Benchmark.cpp`)

1. Run each algorithm once to capture deterministic statistics and the path.
2. **Warm up** (default 3 discarded runs) so WASM tier-up and caches do not bias the first samples.
3. **Calibrate**: double the batch size until one batch spans at least `minSampleMicros` (default 5 ms). This matters because browsers coarsen `performance.now()` (roughly 5 µs to 1 ms depending on browser and cross-origin isolation) while small searches finish in microseconds.
4. **Sample**: take `samples` timings (default 11) per algorithm, **interleaved** across algorithms so slow drift (thermal, throttling) affects all equally.
5. Report the **median** per-run time with the interquartile range and the minimum.

The traced run used for animation is a different execution from the timed runs: `NullRecorder` compiles to nothing, so timing carries no tracing overhead. Tests assert that traced and untraced runs return identical results.

## Reading results

- Differences inside the IQR are noise. The dashboard and Race Mode verdict say "too close to call" instead of naming a winner.
- Native builds (`pathcore_bench`) use a nanosecond clock and run the same code, so native-versus-WASM comparisons are straightforward.
- Never compare numbers across machines or browsers; compare algorithms on the same grid in the same session.
- Results depend on the grid. Seeds are shown in the UI and reproduce identically everywhere, so a grid can be shared.

## Memory

`peakSearchBytes` counts bytes requested by the search's own containers (`std::pmr` containers over a counting resource) and records the peak, including transient peaks while a vector reallocates.

It does **not** include allocator bookkeeping, fragmentation, the stack, the returned path, the grid itself or the WebAssembly runtime. It is a measurement of search state, not of process memory. It is useful for comparing algorithms (for example DFS's stack against Dijkstra's heap) and should not be quoted as a total footprint.

## Known limitation

Every search initializes `O(V)` per-node arrays, so tiny searches on large grids are dominated by setup. This is measured honestly rather than hidden.
