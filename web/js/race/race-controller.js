import { Timeline, Player } from '../model/trace.js';
import { GridRenderer } from '../render/grid-renderer.js';
import { ALGORITHMS } from '../engine/protocol.js';

/**
 * Race Mode: one traced engine run per algorithm, replayed on a shared clock in a 2x2 layout.
 *  - 'steps': every lane advances at the same number of expansions per second (shows search efficiency).
 *  - 'time':  each lane's duration is proportional to its measured engine median time
 *             (shows real cost per expansion, e.g. heap vs queue). Animation speed itself is not a benchmark.
 */
export class Race {
  constructor(root, model, runs, mode) {
    this.root = root;
    this.model = model;
    this.mode = mode;
    this.elapsedMs = 0;
    this.finishOrder = [];
    root.replaceChildren();
    this.lanes = runs.map((run) => {
      const el = document.createElement('article');
      el.className = 'lane';
      const title = document.createElement('header');
      const name = document.createElement('h3');
      name.textContent = ALGORITHMS.find((a) => a.id === run.algorithm).name;
      const count = document.createElement('span');
      count.className = 'lane-count';
      const badge = document.createElement('span');
      badge.className = 'lane-badge';
      title.append(name, count, badge);
      const host = document.createElement('div');
      host.className = 'lane-host';
      el.append(title, host);
      root.append(el);
      const timeline = new Timeline(run.result);
      const player = new Player(model.rows * model.cols);
      player.load(timeline);
      return { run, el, host, count, badge, timeline, player, renderer: new GridRenderer(host, { interactive: false }), done: false };
    });
    this.reset();
  }

  /** Re-fits every lane to the space currently available (call on resize). */
  layout() {
    const gap = 12;
    const width = (this.root.clientWidth - gap) / 2;
    const height = (this.root.clientHeight - gap) / 2;
    for (const lane of this.lanes) {
      lane.renderer.attach(this.model, lane.player.states, { width: Math.max(40, width - 4), height: Math.max(40, height - 36) });
    }
  }

  setMode(mode, stepsPerSecond) {
    this.mode = mode;
    const longest = Math.max(...this.lanes.map((l) => l.timeline.totalSteps));
    const slowest = Math.max(...this.lanes.map((l) => l.run.timing?.medianMicros ?? 1));
    const baseMs = (longest / stepsPerSecond) * 1000;
    if (this.baseMs) this.elapsedMs *= baseMs / this.baseMs; // keep each lane's progress when speed changes
    this.baseMs = baseMs;
    for (const lane of this.lanes) {
      lane.durationMs = mode === 'time' ? baseMs * ((lane.run.timing?.medianMicros ?? slowest) / slowest) : (lane.timeline.totalSteps / stepsPerSecond) * 1000;
    }
    this.stepsPerSecond = stepsPerSecond;
  }

  refreshPalette() {
    for (const lane of this.lanes) lane.renderer.refreshPalette();
  }

  reset() {
    this.elapsedMs = 0;
    this.finishOrder = [];
    for (const lane of this.lanes) {
      lane.done = false;
      lane.badge.textContent = '';
      lane.el.classList.remove('finished');
      const frame = lane.player.seek(0);
      frame.full = true;
      if (lane.renderer.model) lane.renderer.renderFrame(lane.player, frame); // not attached until layout()
      this.#label(lane);
    }
  }

  /** Advances the shared clock; returns true once every lane has finished. */
  tick(dtMs) {
    this.elapsedMs += dtMs;
    for (const lane of this.lanes) {
      const total = lane.timeline.totalSteps;
      const progress = lane.durationMs > 0 ? Math.min(1, this.elapsedMs / lane.durationMs) : 1;
      const frame = lane.player.seek(Math.round(progress * total));
      lane.renderer.renderFrame(lane.player, frame);
      this.#label(lane);
      if (!lane.done && lane.player.done) {
        lane.done = true;
        this.finishOrder.push(lane.run.algorithm);
        lane.el.classList.add('finished');
        const place = this.finishOrder.length;
        lane.badge.textContent = lane.run.summary.status === 'found' ? `finished ${ordinal(place)}` : 'no path';
      }
    }
    return this.lanes.every((l) => l.done);
  }

  #label(lane) {
    const s = lane.timeline.statsAt(lane.player.step);
    lane.count.textContent = `${s.expanded.toLocaleString()} expanded`;
  }
}

const ordinal = (n) => ['', '1st', '2nd', '3rd', '4th'][n] ?? `${n}th`;
