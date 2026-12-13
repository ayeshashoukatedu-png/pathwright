import { barChart, formatNumber } from '../charts/bar-chart.js';
import { ALGORITHMS } from '../engine/protocol.js';

const nameOf = (id) => ALGORITHMS.find((a) => a.id === id).name;
const keyOf = (id) => ALGORITHMS.find((a) => a.id === id).key;

export const formatMicros = (us) => (us >= 1000 ? `${formatNumber(us / 1000, 2)} ms` : `${formatNumber(us, us < 10 ? 2 : 1)} µs`);

/**
 * Picks the fastest algorithm but refuses to name a winner when interquartile ranges overlap:
 * a difference inside the measurement noise is not a result.
 */
export function timingVerdict(entries) {
  const timed = entries
    .filter((e) => e.status === 'found' && e.timing?.samples > 0)
    .sort((a, b) => a.timing.medianMicros - b.timing.medianMicros);
  if (timed.length === 0) return null;
  if (timed.length === 1) return { winner: timed[0], runnerUp: null, tie: false };
  const [winner, runnerUp] = timed;
  return { winner, runnerUp, tie: winner.timing.p75Micros >= runnerUp.timing.p25Micros };
}

const minimumOf = (entries, pick) => {
  const found = entries.filter((e) => e.status === 'found');
  if (!found.length) return { value: null, ids: [] };
  const value = Math.min(...found.map(pick));
  return { value, ids: found.filter((e) => Math.abs(pick(e) - value) <= 1e-9 * Math.max(1, value)).map((e) => e.algorithm) };
};

const names = (ids) => ids.map(nameOf).join(', ');

/** Verdict rows for Race Mode and the benchmark summary. */
export function verdictRows(entries) {
  const found = entries.filter((e) => e.status === 'found');
  if (!found.length) return [{ label: 'Result', value: 'No algorithm found a path.', detail: 'The destination is unreachable on this grid.' }];
  const expansions = minimumOf(entries, (e) => e.stats.expanded);
  const cost = minimumOf(entries, (e) => e.cost);
  const moves = minimumOf(entries, (e) => e.moves);
  const rows = [
    { label: 'Fewest cells expanded', value: names(expansions.ids), detail: `${formatNumber(expansions.value)} expansions` },
    { label: 'Cheapest path', value: names(cost.ids), detail: `cost ${formatNumber(cost.value, 2)}` },
    { label: 'Fewest moves', value: names(moves.ids), detail: `${formatNumber(moves.value)} moves` },
  ];
  const timing = timingVerdict(entries);
  if (timing) {
    rows.push(timing.tie
      ? { label: 'Fastest compute', value: 'Too close to call', detail: `${nameOf(timing.winner.algorithm)} and ${nameOf(timing.runnerUp.algorithm)} overlap within measurement noise` }
      : { label: 'Fastest compute', value: nameOf(timing.winner.algorithm), detail: `median ${formatMicros(timing.winner.timing.medianMicros)}` });
  }
  const suboptimal = found.filter((e) => e.cost > cost.value + 1e-9).map((e) => e.algorithm);
  if (suboptimal.length) rows.push({ label: 'Not cheapest', value: names(suboptimal), detail: 'These returned a path costing more than the best found.' });
  return rows;
}

const COLUMNS = [
  { head: 'Algorithm', cell: (e) => nameOf(e.algorithm), kind: 'text' },
  { head: 'Result', cell: (e) => (e.status === 'found' ? (e.optimalityGuaranteed ? 'Path, optimal' : 'Path') : e.status === 'unreachable' ? 'No path' : 'Invalid'), kind: 'text' },
  { head: 'Time (median)', cell: (e) => (e.timing?.samples ? formatMicros(e.timing.medianMicros) : '–'), best: (e) => e.timing?.medianMicros, kind: 'num', hint: (e) => (e.timing?.samples ? `IQR ${formatMicros(e.timing.p25Micros)}–${formatMicros(e.timing.p75Micros)}, ${e.timing.samples} samples × ${e.timing.runsPerSample} runs` : '') },
  { head: 'Expanded', cell: (e) => formatNumber(e.stats.expanded), best: (e) => e.stats.expanded, kind: 'num' },
  { head: 'Discovered', cell: (e) => formatNumber(e.stats.discovered), best: (e) => e.stats.discovered, kind: 'num' },
  { head: 'Generated', cell: (e) => formatNumber(e.stats.generated), kind: 'num' },
  { head: 'Max frontier', cell: (e) => formatNumber(e.stats.maxFrontier), kind: 'num' },
  { head: 'Queue ops', cell: (e) => formatNumber(e.stats.frontierOperations), kind: 'num' },
  { head: 'Moves', cell: (e) => (e.status === 'found' ? formatNumber(e.moves) : '–'), best: (e) => (e.status === 'found' ? e.moves : undefined), kind: 'num' },
  { head: 'Path cost', cell: (e) => (e.status === 'found' ? formatNumber(e.cost, 2) : '–'), best: (e) => (e.status === 'found' ? e.cost : undefined), kind: 'num' },
  { head: 'Search memory', cell: (e) => `${formatNumber(e.stats.peakSearchBytes / 1024, 0)} KiB`, best: (e) => e.stats.peakSearchBytes, kind: 'num', hint: () => 'Peak bytes held by the search’s own containers. Excludes the WASM runtime, stack and allocator overhead.' },
];

/** Table + charts + verdict for flat benchmark entries ({algorithm, status, stats, timing, ...}). */
export function renderBenchmark(root, entries, meta) {
  root.replaceChildren();
  const valid = entries.filter((e) => e.status !== 'invalid');
  if (!valid.length) {
    root.append(Object.assign(document.createElement('p'), { className: 'empty', textContent: entries[0]?.error ?? 'Nothing to benchmark.' }));
    return;
  }

  const table = document.createElement('table');
  table.className = 'bench';
  const head = table.createTHead().insertRow();
  for (const c of COLUMNS) {
    const th = document.createElement('th');
    th.scope = 'col';
    th.textContent = c.head;
    if (c.kind === 'num') th.className = 'num';
    head.append(th);
  }
  const bests = COLUMNS.map((c) => {
    if (!c.best) return null;
    const values = valid.map(c.best).filter((v) => v !== undefined && Number.isFinite(v));
    return values.length > 1 ? Math.min(...values) : null;
  });
  const body = table.createTBody();
  for (const e of valid) {
    const row = body.insertRow();
    COLUMNS.forEach((c, i) => {
      const td = row.insertCell();
      td.textContent = c.cell(e);
      if (c.kind === 'num') td.className = 'num';
      if (c.hint) td.title = c.hint(e);
      const v = c.best?.(e);
      if (bests[i] !== null && v !== undefined && Math.abs(v - bests[i]) <= 1e-9 * Math.max(1, bests[i])) td.classList.add('best');
    });
  }
  const scroller = document.createElement('div');
  scroller.className = 'table-scroll';
  scroller.append(table);

  const charts = document.createElement('div');
  charts.className = 'charts';
  const found = valid.filter((e) => e.status === 'found');
  const bar = (e, value, extra = {}) => ({ label: nameOf(e.algorithm), key: keyOf(e.algorithm), value, ...extra });
  const timed = valid.filter((e) => e.timing?.samples);
  if (timed.length) charts.append(barChart({ title: 'Compute time', unit: 'µs, median with IQR', digits: 1, bars: timed.map((e) => bar(e, e.timing.medianMicros, { low: e.timing.p25Micros, high: e.timing.p75Micros })) }));
  charts.append(barChart({ title: 'Cells expanded', bars: valid.map((e) => bar(e, e.stats.expanded)) }));
  if (found.length) charts.append(barChart({ title: 'Path cost', digits: 1, bars: found.map((e) => bar(e, e.cost)) }));
  charts.append(barChart({ title: 'Search memory', unit: 'KiB', bars: valid.map((e) => bar(e, Math.round(e.stats.peakSearchBytes / 1024))) }));

  const verdict = document.createElement('dl');
  verdict.className = 'verdict';
  for (const row of verdictRows(valid)) {
    const dt = document.createElement('dt');
    dt.textContent = row.label;
    const dd = document.createElement('dd');
    dd.textContent = row.value;
    const small = document.createElement('small');
    small.textContent = row.detail;
    dd.append(small);
    verdict.append(dt, dd);
  }

  const note = document.createElement('p');
  note.className = 'note';
  note.textContent = `${meta} Timing is the median of untraced runs inside the WebAssembly worker. Each sample batches several runs so it spans many timer ticks, and the browser timer is deliberately coarse, so differences within the IQR are noise. Animation time is never included.`;
  root.append(verdict, scroller, charts, note);
}
