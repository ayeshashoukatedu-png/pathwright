import test from 'node:test';
import assert from 'node:assert/strict';
import { Timeline, Player, CELL_FRONTIER, CELL_VISITED, CELL_PATH, CELL_NONE } from '../js/model/trace.js';
import { GridModel } from '../js/model/grid-model.js';
import { eventNode, eventType } from '../js/engine/protocol.js';

const pack = (type, node) => ((node << 2) | type) >>> 0;
const D = 0;
const E = 1;

// start=0 expands, discovers 1 and 2; 1 expands, discovers 3; 3 (goal) expands.
const run = () => ({
  events: Uint32Array.from([pack(D, 0), pack(E, 0), pack(D, 1), pack(D, 2), pack(E, 1), pack(D, 3), pack(E, 3)]),
  frontierSizes: Uint32Array.from([2, 2, 1]),
  path: Int32Array.from([0, 1, 3]),
});

test('packed events decode', () => {
  assert.equal(eventType(pack(E, 1234)), 1);
  assert.equal(eventNode(pack(E, 1234)), 1234);
});

test('timeline indexes expansions and path steps', () => {
  const t = new Timeline(run());
  assert.equal(t.expansions, 3);
  assert.equal(t.totalSteps, 6);
  assert.equal(t.eventEnd(0), 1, 'step 0 shows only the start discovery');
  assert.equal(t.eventEnd(1), 4);
  assert.equal(t.eventEnd(3), 7);
  assert.deepEqual(t.statsAt(0), { step: 0, expanded: 0, discovered: 1, frontier: 1, pathCells: 0 });
  assert.deepEqual(t.statsAt(1), { step: 1, expanded: 1, discovered: 3, frontier: 2, pathCells: 0 });
  assert.equal(t.statsAt(5).pathCells, 2);
});

test('player applies steps forward and matches a rebuild after stepping back', () => {
  const p = new Player(4);
  p.load(new Timeline(run()));
  assert.equal(p.states[0], CELL_FRONTIER);
  p.seek(1);
  assert.deepEqual([...p.states], [CELL_VISITED, CELL_FRONTIER, CELL_FRONTIER, CELL_NONE]);
  p.seek(6);
  assert.deepEqual([...p.states], [CELL_PATH, CELL_PATH, CELL_FRONTIER, CELL_PATH]);
  assert.ok(p.done);
  const back = p.seek(2);
  assert.ok(back.full, 'stepping back requests a full redraw');
  const fresh = new Player(4);
  fresh.load(new Timeline(run()));
  fresh.seek(2);
  assert.deepEqual([...p.states], [...fresh.states], 'scrubbing back reproduces the same frame');
});

test('seek clamps and reports changed cells incrementally', () => {
  const p = new Player(4);
  p.load(new Timeline(run()));
  const r = p.seek(1);
  assert.deepEqual(r.changed.sort(), [0, 1, 2]);
  p.seek(999);
  assert.equal(p.step, 6);
  p.seek(-5);
  assert.equal(p.step, 0);
});

test('grid model protects endpoints and snaps them off walls', () => {
  const g = new GridModel(5, 5);
  assert.equal(g.setCell(g.start.row, g.start.col, 0), false);
  g.setCell(0, 0, 0);
  assert.equal(g.isWall(0, 0), true);
  g.start = { row: 0, col: 0 };
  g.snapEndpoints();
  assert.equal(g.isWall(g.start.row, g.start.col), false);
  assert.notDeepEqual(g.start, g.goal);
});

test('grid resize keeps overlapping cells and valid endpoints', () => {
  const g = new GridModel(10, 10);
  g.setCell(1, 1, 0);
  g.setCell(2, 2, 5);
  g.resize(4, 6);
  assert.equal(g.rows, 4);
  assert.equal(g.cols, 6);
  assert.equal(g.isWall(1, 1), true);
  assert.equal(g.weightAt(2, 2), 5);
  assert.ok(g.inBounds(g.start.row, g.start.col) && g.inBounds(g.goal.row, g.goal.col));
});
