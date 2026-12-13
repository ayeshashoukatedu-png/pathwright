import test from 'node:test';
import assert from 'node:assert/strict';
import { timingVerdict, verdictRows, formatMicros } from '../js/ui/dashboard.js';
import { niceMax } from '../js/charts/bar-chart.js';
import { stepsPerSecond } from '../js/playback/clock.js';

const entry = (algorithm, median, p25, p75, extra = {}) => ({
  algorithm, status: 'found', cost: 10, moves: 10, optimalityGuaranteed: true,
  stats: { expanded: 5, discovered: 6, generated: 7, maxFrontier: 3, frontierOperations: 12, peakSearchBytes: 2048 },
  timing: { medianMicros: median, p25Micros: p25, p75Micros: p75, samples: 11, runsPerSample: 4 }, ...extra,
});

test('timing verdict names a winner only when IQRs are disjoint', () => {
  const clear = timingVerdict([entry(0, 100, 95, 105), entry(1, 50, 48, 52)]);
  assert.equal(clear.winner.algorithm, 1);
  assert.equal(clear.tie, false);
  const noisy = timingVerdict([entry(0, 100, 80, 120), entry(1, 95, 90, 110)]);
  assert.equal(noisy.tie, true);
});

test('verdict rows report ties and non-cheapest results', () => {
  const rows = verdictRows([
    entry(0, 100, 99, 101), entry(2, 30, 29, 31, { cost: 14, stats: { expanded: 9, discovered: 9, generated: 9, maxFrontier: 1, frontierOperations: 18, peakSearchBytes: 1 } }),
  ]);
  const byLabel = Object.fromEntries(rows.map((r) => [r.label, r]));
  assert.equal(byLabel['Cheapest path'].value, 'Dijkstra');
  assert.equal(byLabel['Fewest cells expanded'].value, 'Dijkstra');
  assert.equal(byLabel['Fastest compute'].value, 'BFS');
  assert.equal(byLabel['Not cheapest'].value, 'BFS');
});

test('unreachable grids produce a single honest row', () => {
  const rows = verdictRows([{ ...entry(0, 1, 1, 1), status: 'unreachable' }]);
  assert.equal(rows.length, 1);
});

test('formatting helpers', () => {
  assert.equal(formatMicros(2500), `${(2.5).toLocaleString(undefined, { minimumFractionDigits: 2 })} ms`);
  assert.equal(niceMax(0), 1);
  assert.equal(niceMax(73), 100);
  assert.equal(niceMax(4.2), 5);
  assert.ok(stepsPerSecond(0) <= 2 && stepsPerSecond(100) > 5000);
});
