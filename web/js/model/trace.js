import { EVENT_EXPAND, eventNode, eventType } from '../engine/protocol.js';

export const CELL_NONE = 0;
export const CELL_FRONTIER = 1;
export const CELL_VISITED = 2;
export const CELL_PATH = 3;

/**
 * Read-only view of one engine run. A "step" is one expansion plus the discoveries it caused;
 * after the last expansion, each further step reveals one path cell.
 * Nothing here computes a search: it only indexes data produced by the C++ engine.
 */
export class Timeline {
  constructor({ events, frontierSizes, path }) {
    this.events = events;
    this.frontierSizes = frontierSizes;
    this.path = path;
    const positions = [];
    for (let i = 0; i < events.length; i++) if (eventType(events[i]) === EVENT_EXPAND) positions.push(i);
    this.expandPositions = Uint32Array.from(positions);
    this.expansions = positions.length;
    this.totalSteps = this.expansions + path.length;
  }

  /** Events [0, eventEnd(step)) have been applied after `step` steps. */
  eventEnd(step) {
    return step < this.expansions ? this.expandPositions[step] : this.events.length;
  }

  pathRevealed(step) {
    return Math.max(0, Math.min(this.path.length, step - this.expansions));
  }

  statsAt(step) {
    const expanded = Math.min(step, this.expansions);
    const end = this.eventEnd(step);
    return {
      step,
      expanded,
      discovered: end - expanded,
      frontier: expanded > 0 ? this.frontierSizes[expanded - 1] : end > 0 ? 1 : 0,
      pathCells: this.pathRevealed(step),
    };
  }
}

/** Applies events [from, to) to a per-cell state array; reports each touched node. */
export function applyEvents(states, events, from, to, onChange) {
  for (let i = from; i < to; i++) {
    const node = eventNode(events[i]);
    if (eventType(events[i]) === EVENT_EXPAND) states[node] = CELL_VISITED;
    else if (states[node] === CELL_NONE) states[node] = CELL_FRONTIER;
    else continue;
    onChange?.(node);
  }
}

/**
 * Step cursor over a Timeline. Forward steps are incremental; backward steps rebuild from the
 * start, which costs milliseconds even at the 256x256 cap and avoids storing snapshots.
 */
export class Player {
  constructor(cellCount) {
    this.states = new Uint8Array(cellCount);
    this.timeline = null;
    this.step = 0;
    this.eventCursor = 0;
    this.pathCursor = 0;
  }

  load(timeline) {
    this.timeline = timeline;
    this.reset();
  }

  reset() {
    this.states.fill(CELL_NONE);
    this.step = 0;
    this.eventCursor = 0;
    this.pathCursor = 0;
    if (this.timeline) this.#advance(0, null);
    return { full: true, changed: [] };
  }

  get done() {
    return !!this.timeline && this.step >= this.timeline.totalSteps;
  }

  /** Moves to `target` (clamped). Returns { full, changed } for the renderer. */
  seek(target) {
    const tl = this.timeline;
    if (!tl) return { full: false, changed: [] };
    const clamped = Math.max(0, Math.min(tl.totalSteps, Math.floor(target)));
    if (clamped < this.step) {
      this.states.fill(CELL_NONE);
      this.step = 0;
      this.eventCursor = 0;
      this.pathCursor = 0;
      this.#advance(clamped, null);
      return { full: true, changed: [] };
    }
    const changed = [];
    this.#advance(clamped, changed);
    return { full: false, changed };
  }

  #advance(target, changed) {
    const tl = this.timeline;
    const end = tl.eventEnd(target);
    const push = changed ? (n) => changed.push(n) : null;
    applyEvents(this.states, tl.events, this.eventCursor, end, push);
    this.eventCursor = end;
    const reveal = tl.pathRevealed(target);
    for (; this.pathCursor < reveal; this.pathCursor++) {
      const node = tl.path[this.pathCursor];
      this.states[node] = CELL_PATH;
      push?.(node);
    }
    this.step = target;
  }
}
