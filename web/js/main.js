import { EngineClient } from './engine/engine-client.js';
import { ALGORITHMS, WALL, DEFAULT_WEIGHT, MAX_TRACED_DIMENSION, describeHeuristic } from './engine/protocol.js';
import { GridModel } from './model/grid-model.js';
import { Timeline, Player } from './model/trace.js';
import { GridRenderer } from './render/grid-renderer.js';
import { Clock, stepsPerSecond } from './playback/clock.js';
import { Race } from './race/race-controller.js';
import { ALGORITHM_INFO } from './ui/info.js';
import { renderBenchmark } from './ui/dashboard.js';

const $ = (id) => document.getElementById(id);
const nf = (v, d = 0) => Number(v).toLocaleString(undefined, { maximumFractionDigits: d, minimumFractionDigits: d });

/** Wires the UI to the engine. `createEngine` is injectable so the DOM layer can be smoke-tested. */
export function start({ createEngine = () => new EngineClient() } = {}) {
  const app = { mode: 'single', tool: 'wall', model: new GridModel(24, 48), player: null, timeline: null, summary: null, race: null, raceEntries: null, busy: false, engineReady: false };
  const renderer = new GridRenderer($('grid-host'));
  let engine = null;
  let acc = 0;

  // ---------- helpers ----------
  const setStatus = (text, isError = false) => {
    const el = $('status');
    el.textContent = text;
    el.classList.toggle('error', isError);
  };
  const readOptions = () => ({
    diagonal: $('diagonal').checked,
    heuristic: Number($('heuristic').value),
    heuristicWeight: Math.max(1, Number($('hweight').value) || 1),
  });
  const speedSps = () => stepsPerSecond(Number($('speed').value));
  const reducedMotion = () => window.matchMedia?.('(prefers-reduced-motion: reduce)').matches ?? false;
  const algoKey = () => ALGORITHMS.find((a) => a.id === Number($('algorithm').value)).key;
  const algoName = (id) => ALGORITHMS.find((a) => a.id === id).name;

  function newPlayer() {
    app.player = new Player(app.model.rows * app.model.cols);
    renderer.states = app.player.states;
  }

  function fitSingle() {
    const wrap = $('grid-wrap');
    renderer.attach(app.model, app.player.states, { width: Math.max(40, wrap.clientWidth - 24), height: Math.max(40, wrap.clientHeight - 24) });
  }

  function updateControls() {
    const single = app.mode === 'single';
    const hasRun = single && !!app.timeline;
    $('run').disabled = app.busy || !app.engineReady;
    $('run-benchmark').disabled = app.busy || !app.engineReady;
    $('play').disabled = !(hasRun || (!single && app.race));
    $('step-back').disabled = !hasRun;
    $('step-forward').disabled = !hasRun;
    $('rewind').disabled = !(hasRun || (!single && app.race));
    $('scrub').disabled = !hasRun;
    $('play').textContent = (single ? singleClock : raceClock).running ? 'Pause' : 'Play';
    $('astar-options').hidden = !(app.mode === 'race' || algoKey() === 'astar');
    $('race-mode-field').hidden = single;
    $('heuristic-note').textContent = describeHeuristic(Number($('heuristic').value), $('diagonal').checked, Math.max(1, Number($('hweight').value) || 1));
  }

  function showInfo() {
    const info = ALGORITHM_INFO[algoKey()];
    $('info-name').textContent = algoName(Number($('algorithm').value));
    $('info-summary').textContent = info.summary;
    $('info-guarantee').textContent = info.guarantee;
    $('info-time').textContent = info.time;
    $('info-space').textContent = info.space;
    $('info-note').textContent = info.note;
  }

  function resetStats() {
    for (const id of ['step', 'expanded', 'discovered', 'frontier', 'moves', 'cost']) $(`st-${id}`).textContent = '–';
    $('optimality').hidden = true;
  }

  function showStats() {
    if (!app.timeline) return resetStats();
    const s = app.timeline.statsAt(app.player.step);
    $('st-step').textContent = `${nf(s.step)} / ${nf(app.timeline.totalSteps)}`;
    $('st-expanded').textContent = nf(s.expanded);
    $('st-discovered').textContent = nf(s.discovered);
    $('st-frontier').textContent = nf(s.frontier);
    const found = app.summary.status === 'found';
    const finished = app.player.done;
    $('st-moves').textContent = found ? (finished ? nf(app.summary.moves) : `${nf(s.pathCells > 0 ? s.pathCells - 1 : 0)} of ${nf(app.summary.moves)}`) : app.summary.status === 'unreachable' && finished ? 'no path' : '–';
    $('st-cost').textContent = found && finished ? nf(app.summary.cost, 2) : '–';
    const badge = $('optimality');
    badge.hidden = !finished;
    if (finished) {
      badge.textContent = !found ? 'No path exists' : app.summary.optimalityGuaranteed ? 'Cost guaranteed minimal' : 'Cost not guaranteed minimal';
      badge.className = `badge ${!found ? 'neutral' : app.summary.optimalityGuaranteed ? 'good' : 'warn'}`;
    }
  }

  function invalidate() {
    if (app.timeline) {
      singleClock.stop();
      app.timeline = null;
      app.summary = null;
      app.player.timeline = null;
      app.player.reset();
      renderer.pathNodes = null;
      renderer.revealed = 0;
      renderer.drawAll();
      resetStats();
      $('scrub').value = 0;
      $('scrub').max = 0;
      updateControls();
    }
  }

  // ---------- single run playback ----------
  function goTo(step) {
    const frame = app.player.seek(step);
    renderer.renderFrame(app.player, frame);
    $('scrub').value = app.player.step;
    showStats();
  }

  function announceResult() {
    const s = app.summary;
    const name = algoName(s.algorithm);
    setStatus(s.status === 'found'
      ? `${name} found a path: ${nf(s.moves)} moves, cost ${nf(s.cost, 2)}. ${s.optimalityGuaranteed ? 'The cost is guaranteed minimal.' : 'The cost is not guaranteed minimal.'} ${nf(s.stats.expanded)} cells expanded.`
      : `${name}: no path exists. All ${nf(s.stats.expanded)} reachable cells were searched.`);
  }

  const singleClock = new Clock((dt) => {
    acc += (dt * speedSps()) / 1000;
    const n = Math.floor(acc);
    if (n < 1) return;
    acc -= n;
    goTo(app.player.step + n);
    if (app.player.done) { singleClock.stop(); announceResult(); updateControls(); }
  });

  function togglePlay() {
    const clock = app.mode === 'single' ? singleClock : raceClock;
    if (clock.running) { clock.stop(); return updateControls(); }
    if (app.mode === 'single') {
      if (!app.timeline) return;
      if (app.player.done) goTo(0);
    } else if (!app.race) return;
    else if (app.race.lanes.every((l) => l.done)) { app.race.reset(); }
    clock.start();
    updateControls();
  }

  async function runSingle() {
    singleClock.stop();
    setStatus('Running in the C++ engine…');
    const reply = await engine.run({ model: app.model, options: readOptions(), algorithms: [Number($('algorithm').value)] });
    const result = reply.payload[0];
    if (result.summary.status === 'invalid') throw new Error(result.summary.error);
    app.summary = result.summary;
    app.timeline = new Timeline(result);
    app.player.load(app.timeline);
    renderer.renderFrame(app.player, { full: true, changed: [] });
    $('scrub').max = app.timeline.totalSteps;
    $('scrub').value = 0;
    $('st-roundtrip').textContent = `${nf(reply.roundTripMs, 1)} ms`;
    acc = 0;
    showStats();
    if (reducedMotion()) { goTo(app.timeline.totalSteps); announceResult(); }
    else { setStatus('Playing…'); singleClock.start(); }
  }

  // ---------- race mode ----------
  const raceClock = new Clock((dt) => {
    if (app.race.tick(dt)) { raceClock.stop(); finishRace(); updateControls(); }
  });

  function finishRace() {
    renderBenchmark($('benchmark-out'), app.raceEntries, `Race on a ${app.model.rows}×${app.model.cols} grid${$('diagonal').checked ? ' with diagonals' : ''}.`);
    setStatus(`Race finished. Finishing order here reflects ${$('race-mode').value === 'steps' ? 'expansion counts' : 'measured engine time'}; see the verdict below.`);
  }

  async function runRace() {
    raceClock.stop();
    setStatus('Running all four algorithms in the C++ engine…');
    const options = readOptions();
    const ids = ALGORITHMS.map((a) => a.id);
    const traced = await engine.run({ model: app.model, options, algorithms: ids });
    const timed = await engine.benchmark({ model: app.model, options, algorithms: ids }, { warmupRuns: 3, samples: 9, minSampleMicros: 4000 });
    const bad = traced.payload.find((r) => r.summary.status === 'invalid');
    if (bad) throw new Error(bad.summary.error);
    const runs = ids.map((id, i) => ({ algorithm: id, result: traced.payload[i], summary: traced.payload[i].summary, timing: timed.payload[i].timing }));
    app.raceEntries = timed.payload;
    app.race?.root.replaceChildren();
    app.race = new Race($('race-view'), app.model, runs, $('race-mode').value);
    app.race.layout();
    app.race.setMode($('race-mode').value, speedSps());
    $('benchmark-out').replaceChildren(Object.assign(document.createElement('p'), { className: 'empty', textContent: 'The verdict appears when the race finishes.' }));
    $('st-roundtrip').textContent = `${nf(traced.roundTripMs, 1)} ms`;
    if (reducedMotion()) { app.race.tick(1e9); finishRace(); }
    else { setStatus('Racing…'); raceClock.start(); }
  }

  async function runBenchmark() {
    setStatus('Benchmarking all four algorithms in the engine…');
    const reply = await engine.benchmark({ model: app.model, options: readOptions(), algorithms: ALGORITHMS.map((a) => a.id) }, { warmupRuns: 3, samples: 11, minSampleMicros: 5000 });
    const { model } = app;
    renderBenchmark($('benchmark-out'), reply.payload, `${model.rows}×${model.cols} grid${$('diagonal').checked ? ', diagonals on' : ''}.`);
    setStatus('Benchmark complete.');
  }

  async function guarded(task) {
    if (app.busy) return;
    app.busy = true;
    updateControls();
    try { await task(); } catch (error) { setStatus(error.message, true); }
    app.busy = false;
    updateControls();
  }

  // ---------- grid editing ----------
  function paintValueFor(row, col) {
    const weight = Number($('weight').value);
    if (app.tool === 'erase') return DEFAULT_WEIGHT;
    if (app.tool === 'weight') return app.model.weightAt(row, col) === weight ? DEFAULT_WEIGHT : weight;
    return app.model.isWall(row, col) ? DEFAULT_WEIGHT : WALL;
  }

  function* lineBetween(a, b) {
    const n = Math.max(Math.abs(b.row - a.row), Math.abs(b.col - a.col));
    if (n === 0) { yield b; return; }
    for (let i = 1; i <= n; i++) yield { row: Math.round(a.row + ((b.row - a.row) * i) / n), col: Math.round(a.col + ((b.col - a.col) * i) / n) };
  }

  function placeEndpoint(which, { row, col }) {
    const previous = app.model[which];
    if (!app.model.moveEndpoint(which, row, col)) return false;
    invalidate();
    renderer.drawCellAt(previous.row, previous.col);
    renderer.drawCellAt(row, col);
    return true;
  }

  function paint(cell, value) {
    if (!app.model.setCell(cell.row, cell.col, value)) return;
    invalidate();
    renderer.drawCellAt(cell.row, cell.col);
  }

  let drag = null;
  const overlay = renderer.overlay;
  overlay.addEventListener('pointerdown', (e) => {
    if (app.mode !== 'single' || e.button !== 0) return;
    const cell = renderer.cellAt(e.clientX, e.clientY);
    if (!cell) return;
    overlay.setPointerCapture?.(e.pointerId);
    const { model } = app;
    if (model.isStart(cell.row, cell.col)) drag = { kind: 'start', last: cell };
    else if (model.isGoal(cell.row, cell.col)) drag = { kind: 'goal', last: cell };
    else if (app.tool === 'start' || app.tool === 'goal') { drag = { kind: app.tool, last: cell }; placeEndpoint(app.tool, cell); }
    else { drag = { kind: 'paint', value: paintValueFor(cell.row, cell.col), last: cell }; paint(cell, drag.value); }
  });
  overlay.addEventListener('pointermove', (e) => {
    const cell = renderer.cellAt(e.clientX, e.clientY);
    if (drag && cell) {
      for (const step of lineBetween(drag.last, cell)) {
        if (drag.kind === 'paint') paint(step, drag.value);
        else placeEndpoint(drag.kind, step);
      }
      drag.last = cell;
    }
    renderer.hover = cell;
    renderer.drawOverlay();
  });
  const endDrag = () => { drag = null; };
  overlay.addEventListener('pointerup', endDrag);
  overlay.addEventListener('pointercancel', endDrag);
  overlay.addEventListener('pointerleave', () => { renderer.hover = null; renderer.drawOverlay(); });

  // Keyboard editing: arrows move a cursor, Space/Enter applies the current tool.
  const host = $('grid-host');
  const describeCell = ({ row, col }) => {
    const m = app.model;
    const kind = m.isStart(row, col) ? 'start' : m.isGoal(row, col) ? 'destination' : m.isWall(row, col) ? 'wall' : m.weightAt(row, col) > 1 ? `weight ${m.weightAt(row, col)}` : 'open';
    return `Row ${row + 1}, column ${col + 1}: ${kind}`;
  };
  host.addEventListener('focus', () => {
    renderer.cursor ??= { ...app.model.start };
    renderer.drawOverlay();
    setStatus(describeCell(renderer.cursor));
  });
  host.addEventListener('blur', () => { renderer.cursor = null; renderer.drawOverlay(); });
  host.addEventListener('keydown', (e) => {
    const c = renderer.cursor;
    if (!c) return;
    const moves = { ArrowUp: [-1, 0], ArrowDown: [1, 0], ArrowLeft: [0, -1], ArrowRight: [0, 1] };
    if (moves[e.key]) {
      const [dr, dc] = moves[e.key];
      if (app.model.inBounds(c.row + dr, c.col + dc)) renderer.cursor = { row: c.row + dr, col: c.col + dc };
      e.preventDefault();
    } else if (e.key === ' ' || e.key === 'Enter') {
      if (app.tool === 'start' || app.tool === 'goal') placeEndpoint(app.tool, c);
      else paint(c, paintValueFor(c.row, c.col));
      e.preventDefault();
    } else return;
    renderer.drawOverlay();
    setStatus(describeCell(renderer.cursor));
  });

  // ---------- wiring ----------
  document.querySelectorAll('[data-tool]').forEach((button) => button.addEventListener('click', () => {
    app.tool = button.dataset.tool;
    document.querySelectorAll('[data-tool]').forEach((b) => b.setAttribute('aria-checked', String(b === button)));
  }));

  $('run').addEventListener('click', () => guarded(app.mode === 'single' ? runSingle : runRace));
  $('run-benchmark').addEventListener('click', () => guarded(runBenchmark));
  $('play').addEventListener('click', togglePlay);
  $('step-forward').addEventListener('click', () => { singleClock.stop(); goTo(app.player.step + 1); if (app.player.done) announceResult(); updateControls(); });
  $('step-back').addEventListener('click', () => { singleClock.stop(); goTo(app.player.step - 1); updateControls(); });
  $('rewind').addEventListener('click', () => {
    if (app.mode === 'single') { singleClock.stop(); goTo(0); } else { raceClock.stop(); app.race?.reset(); }
    updateControls();
  });
  $('scrub').addEventListener('input', () => { singleClock.stop(); goTo(Number($('scrub').value)); updateControls(); });
  $('speed').addEventListener('input', () => app.race?.setMode($('race-mode').value, speedSps()));
  $('race-mode').addEventListener('change', () => { if (app.race) { raceClock.stop(); app.race.setMode($('race-mode').value, speedSps()); app.race.reset(); updateControls(); } });

  $('algorithm').addEventListener('change', () => { showInfo(); invalidate(); updateControls(); });
  for (const id of ['diagonal', 'heuristic', 'hweight']) $(id).addEventListener('change', () => { invalidate(); updateControls(); });

  $('apply-size').addEventListener('click', () => {
    const clamp = (v) => Math.max(3, Math.min(MAX_TRACED_DIMENSION, Math.round(Number(v)) || 3));
    const rows = clamp($('rows').value);
    const cols = clamp($('cols').value);
    $('rows').value = rows;
    $('cols').value = cols;
    app.model.resize(rows, cols);
    singleClock.stop();
    app.timeline = null;
    newPlayer();
    resetStats();
    fitSingle();
    updateControls();
    setStatus(`Grid resized to ${rows} × ${cols}.`);
  });

  $('generator').addEventListener('change', () => { $('scatter-options').hidden = $('generator').value === 'maze'; });
  $('wall-density').addEventListener('input', () => { $('wall-density-out').textContent = `${$('wall-density').value}%`; });
  $('weight-density').addEventListener('input', () => { $('weight-density-out').textContent = `${$('weight-density').value}%`; });
  $('generate').addEventListener('click', () => guarded(async () => {
    const { model } = app;
    const cells = await engine.generate({
      kind: $('generator').value, rows: model.rows, cols: model.cols, seed: Math.max(0, Math.floor(Number($('seed').value) || 0)),
      wallDensity: Number($('wall-density').value) / 100, weightDensity: Number($('weight-density').value) / 100, weight: Number($('weight').value),
    });
    model.replaceCells(cells);
    invalidate();
    renderer.drawAll();
    setStatus(`Generated with seed ${$('seed').value}. The same seed always produces the same grid.`);
  }));

  const clearer = (id, action) => $(id).addEventListener('click', () => { action(); invalidate(); renderer.drawAll(); });
  clearer('clear-walls', () => app.model.clearWalls());
  clearer('clear-weights', () => app.model.clearWeights());
  clearer('clear-all', () => app.model.clearAll());
  $('clear-search').addEventListener('click', () => { invalidate(); app.race?.reset(); });

  function setMode(mode) {
    app.mode = mode;
    singleClock.stop();
    raceClock.stop();
    $('mode-single').setAttribute('aria-checked', String(mode === 'single'));
    $('mode-race').setAttribute('aria-checked', String(mode === 'race'));
    $('single-view').hidden = mode !== 'single';
    $('race-view').hidden = mode !== 'race';
    if (mode === 'race') {
      if (!app.race) $('race-view').replaceChildren(Object.assign(document.createElement('p'), { className: 'empty', textContent: 'Press Run to start all four algorithms on this grid.' }));
      else app.race.layout();
      setStatus('Race mode: the same grid, the same start and destination, four algorithms.');
    } else fitSingle();
    updateControls();
  }
  $('mode-single').addEventListener('click', () => setMode('single'));
  $('mode-race').addEventListener('click', () => setMode('race'));

  function applyTheme(theme) {
    document.documentElement.dataset.theme = theme;
    $('theme').textContent = theme === 'dark' ? 'Light' : 'Dark';
    $('theme').setAttribute('aria-label', `Switch to ${theme === 'dark' ? 'light' : 'dark'} theme`);
    renderer.refreshPalette();
    app.race?.refreshPalette();
    try { localStorage.setItem('pathwright-theme', theme); } catch { /* storage may be unavailable */ }
  }
  $('theme').addEventListener('click', () => applyTheme(document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark'));

  let resizeFrame = 0;
  new ResizeObserver(() => {
    cancelAnimationFrame(resizeFrame);
    resizeFrame = requestAnimationFrame(() => { if (app.mode === 'single') fitSingle(); else app.race?.layout(); });
  }).observe(document.querySelector('.stage'));

  // ---------- boot ----------
  try { const saved = localStorage.getItem('pathwright-theme'); if (saved) applyTheme(saved); } catch { /* ignore */ }
  newPlayer();
  showInfo();
  $('scatter-options').hidden = true;
  fitSingle();
  updateControls();

  try {
    engine = createEngine();
    engine.ready.then(() => {
      app.engineReady = true;
      setStatus('Engine ready. Draw walls, then press Run.');
      updateControls();
    }, (error) => {
      const banner = $('engine-banner');
      banner.hidden = false;
      banner.textContent = `${error.message} The WebAssembly engine has to be built first: run "cmake --preset wasm-release && cmake --build --preset wasm-release" with Emscripten active, then reload.`;
      setStatus('Engine unavailable. You can still edit the grid.', true);
    });
  } catch (error) {
    setStatus(error.message, true);
  }
  return { app, renderer };
}
