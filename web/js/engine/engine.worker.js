// Hosts the WebAssembly engine off the main thread so long benchmarks never freeze the UI.
// Protocol: every request carries an id; the reply is { id, ok, payload | error }.
import createPathCore from '../../engine/pathcore.js';

let engine = null;
const ready = createPathCore().then((module) => { engine = new module.Engine(); });

function loadGrid({ rows, cols, cells }) {
  const view = engine.prepareGrid(rows, cols);
  if (!view) throw new Error('Grid dimensions are outside the supported range.');
  view.set(cells); // written straight into WASM linear memory
}

const queryOf = (m, algorithm, trace) => ({
  algorithm,
  start: m.start,
  goal: m.goal,
  diagonal: m.options.diagonal,
  heuristic: m.options.heuristic,
  heuristicWeight: m.options.heuristicWeight,
  trace,
});

const handlers = {
  // Traced runs for visualization. One result per requested algorithm (Race Mode sends four).
  run(m, transfer) {
    loadGrid(m);
    return m.algorithms.map((algorithm) => {
      const summary = engine.run(queryOf(m, algorithm, true));
      if (summary.status === 'invalid') return { summary };
      // Copy out immediately: any later WASM allocation may grow memory and detach these views.
      const result = {
        summary,
        events: engine.events().slice(),
        frontierSizes: engine.frontierSizes().slice(),
        path: engine.path().slice(),
      };
      transfer.push(result.events.buffer, result.frontierSizes.buffer, result.path.buffer);
      return result;
    });
  },

  benchmark(m) {
    loadGrid(m);
    const result = engine.benchmark({ ...queryOf(m, 0, false), algorithms: m.algorithms, ...m.config });
    if (!Array.isArray(result)) throw new Error(result.error ?? 'Benchmark failed.');
    return result;
  },

  generate(m, transfer) {
    const view = engine.generate(m.config);
    if (!view) throw new Error('Grid is too small for this generator.');
    const cells = view.slice();
    transfer.push(cells.buffer);
    return { cells };
  },
};

self.onmessage = async ({ data }) => {
  const { id, type } = data;
  const started = performance.now();
  try {
    await ready;
    const transfer = [];
    const payload = handlers[type](data, transfer);
    self.postMessage({ id, ok: true, payload, workerMs: performance.now() - started }, transfer);
  } catch (error) {
    self.postMessage({ id, ok: false, error: String(error?.message ?? error) });
  }
};

ready.then(() => self.postMessage({ id: 0, ok: true, payload: 'ready' }), (error) =>
  self.postMessage({ id: 0, ok: false, error: `Engine failed to load: ${error?.message ?? error}` }));
