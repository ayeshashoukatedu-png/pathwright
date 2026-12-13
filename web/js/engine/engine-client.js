// Promise API over the worker. The main thread never runs search code.
export class EngineClient {
  #worker;
  #pending = new Map();
  #nextId = 1;
  ready;

  constructor() {
    this.#worker = new Worker(new URL('./engine.worker.js', import.meta.url), { type: 'module' });
    this.ready = new Promise((resolve, reject) => this.#pending.set(0, { resolve, reject, sent: 0 }));
    this.#worker.onmessage = ({ data }) => {
      const entry = this.#pending.get(data.id);
      if (!entry) return;
      this.#pending.delete(data.id);
      if (!data.ok) return entry.reject(new Error(data.error));
      entry.resolve(data.id === 0 ? data.payload : { payload: data.payload, workerMs: data.workerMs, roundTripMs: performance.now() - entry.sent });
    };
    this.#worker.onerror = (e) => this.#pending.get(0)?.reject(new Error(e.message || 'Worker failed to start.'));
  }

  #request(type, body, transfer = []) {
    const id = this.#nextId++;
    return new Promise((resolve, reject) => {
      this.#pending.set(id, { resolve, reject, sent: performance.now() });
      this.#worker.postMessage({ id, type, ...body }, transfer);
    });
  }

  #gridBody({ model, options, algorithms }) {
    const cells = model.cells.slice(); // transferable copy; the model keeps its own buffer
    return { transfer: [cells.buffer], body: { rows: model.rows, cols: model.cols, cells, start: model.start, goal: model.goal, options, algorithms } };
  }

  /** Traced runs: resolves { payload: [{summary, events, frontierSizes, path}], workerMs, roundTripMs }. */
  run(args) {
    const { body, transfer } = this.#gridBody(args);
    return this.#request('run', body, transfer);
  }

  /** Untraced timed runs: resolves { payload: [{summary..., timing}] }. */
  benchmark(args, config) {
    const { body, transfer } = this.#gridBody(args);
    return this.#request('benchmark', { ...body, config }, transfer);
  }

  /** Seeded generation inside the engine so seeds reproduce identically everywhere. */
  async generate(config) {
    const reply = await this.#request('generate', { config });
    return reply.payload.cells;
  }
}
