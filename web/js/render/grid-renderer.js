import { WALL } from '../engine/protocol.js';
import { CELL_FRONTIER, CELL_VISITED, CELL_PATH } from '../model/trace.js';

const cssVar = (name) => getComputedStyle(document.documentElement).getPropertyValue(name).trim();

/** Reads the palette from CSS custom properties so theme changes need no JS colour tables. */
export function readPalette() {
  return {
    line: cssVar('--grid-line'), empty: cssVar('--cell-empty'), wall: cssVar('--cell-wall'),
    weight: cssVar('--cell-weight'), weightInk: cssVar('--cell-weight-ink'),
    frontier: cssVar('--cell-frontier'), visited: cssVar('--cell-visited'), path: cssVar('--cell-path'),
    start: cssVar('--cell-start'), goal: cssVar('--cell-goal'), focus: cssVar('--focus'),
  };
}

/**
 * Two stacked canvases: `base` holds cells and is redrawn only where state changed;
 * `overlay` holds the path line, hover and keyboard cursor and is cheap to clear.
 */
export class GridRenderer {
  constructor(container, { interactive = true } = {}) {
    this.container = container;
    this.base = document.createElement('canvas');
    this.overlay = document.createElement('canvas');
    this.overlay.className = 'overlay';
    container.append(this.base, this.overlay);
    this.interactive = interactive;
    this.cell = 10;
    this.model = null;
    this.states = null;
    this.hover = null;
    this.cursor = null;
    this.palette = readPalette();
  }

  refreshPalette() {
    this.palette = readPalette();
    if (this.model) this.drawAll();
  }

  /** Fits the grid into the container and (re)allocates canvases. */
  attach(model, states, available) {
    this.model = model;
    this.states = states;
    const box = available ?? this.container.getBoundingClientRect();
    this.cell = Math.max(2, Math.floor(Math.min(box.width / model.cols, box.height / model.rows)));
    const w = this.cell * model.cols;
    const h = this.cell * model.rows;
    const dpr = window.devicePixelRatio || 1;
    for (const canvas of [this.base, this.overlay]) {
      canvas.width = Math.round(w * dpr);
      canvas.height = Math.round(h * dpr);
      canvas.style.width = `${w}px`;
      canvas.style.height = `${h}px`;
      canvas.getContext('2d').setTransform(dpr, 0, 0, dpr, 0, 0);
    }
    this.container.style.width = `${w}px`;
    this.container.style.height = `${h}px`;
    this.drawAll();
  }

  drawAll() {
    const { model, base, palette } = this;
    const ctx = base.getContext('2d');
    ctx.fillStyle = palette.line;
    ctx.fillRect(0, 0, this.cell * model.cols, this.cell * model.rows);
    for (let r = 0; r < model.rows; r++) for (let c = 0; c < model.cols; c++) this.#drawCell(ctx, r, c);
    this.drawOverlay();
  }

  drawNodes(nodes) {
    const ctx = this.base.getContext('2d');
    for (const n of nodes) this.#drawCell(ctx, Math.floor(n / this.model.cols), n % this.model.cols);
  }

  drawCellAt(row, col) {
    this.#drawCell(this.base.getContext('2d'), row, col);
  }

  #drawCell(ctx, r, c) {
    const { model, palette, cell } = this;
    const weight = model.weightAt(r, c);
    const state = this.states?.[model.index(r, c)] ?? 0;
    const gap = cell >= 6 ? 1 : 0;
    const x = c * cell;
    const y = r * cell;
    let fill = palette.empty;
    if (weight === WALL) fill = palette.wall;
    else if (state === CELL_PATH) fill = palette.path;
    else if (state === CELL_VISITED) fill = palette.visited;
    else if (state === CELL_FRONTIER) fill = palette.frontier;
    else if (weight > 1) fill = palette.weight;
    ctx.fillStyle = fill;
    ctx.fillRect(x + gap, y + gap, cell - gap, cell - gap);

    if (weight > 1 && state !== 0 && state !== CELL_PATH) {
      // Weighted cells that were searched keep a corner mark so terrain stays visible under the search colours.
      ctx.fillStyle = palette.weight;
      ctx.fillRect(x + gap, y + gap, Math.max(2, cell * 0.35), Math.max(2, cell * 0.35));
    }
    if (weight > 1 && cell >= 16) {
      ctx.fillStyle = palette.weightInk;
      ctx.font = `600 ${Math.floor(cell * 0.5)}px Archivo, system-ui, sans-serif`;
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(String(weight), x + cell / 2 + 0.5, y + cell / 2 + 1);
    }
    if (model.isStart(r, c)) this.#marker(ctx, x, y, palette.start, 'start');
    else if (model.isGoal(r, c)) this.#marker(ctx, x, y, palette.goal, 'goal');
  }

  // Start is a solid triangle, destination a target ring: distinguishable without colour.
  #marker(ctx, x, y, colour, kind) {
    const s = this.cell;
    const cx = x + s / 2;
    const cy = y + s / 2;
    ctx.fillStyle = colour;
    ctx.strokeStyle = colour;
    ctx.fillRect(x + 1, y + 1, s - 1, s - 1);
    ctx.fillStyle = cssVar('--marker-ink');
    ctx.strokeStyle = cssVar('--marker-ink');
    ctx.lineWidth = Math.max(1.5, s * 0.1);
    ctx.beginPath();
    if (kind === 'start') {
      ctx.moveTo(cx - s * 0.18, cy - s * 0.24);
      ctx.lineTo(cx + s * 0.28, cy);
      ctx.lineTo(cx - s * 0.18, cy + s * 0.24);
      ctx.closePath();
      ctx.fill();
    } else {
      ctx.arc(cx, cy, s * 0.26, 0, Math.PI * 2);
      ctx.stroke();
      ctx.beginPath();
      ctx.arc(cx, cy, Math.max(1, s * 0.07), 0, Math.PI * 2);
      ctx.fill();
    }
  }

  /** Path line through revealed path nodes plus hover and keyboard cursor outlines. */
  drawOverlay(pathNodes = this.pathNodes, revealed = this.revealed) {
    this.pathNodes = pathNodes;
    this.revealed = revealed;
    const { model, cell, palette } = this;
    const ctx = this.overlay.getContext('2d');
    ctx.clearRect(0, 0, cell * model.cols, cell * model.rows);
    if (pathNodes && revealed > 1 && cell >= 4) {
      ctx.strokeStyle = cssVar('--path-line');
      ctx.lineWidth = Math.max(1.5, cell * 0.16);
      ctx.lineJoin = 'round';
      ctx.lineCap = 'round';
      ctx.beginPath();
      for (let i = 0; i < revealed; i++) {
        const n = pathNodes[i];
        const px = (n % model.cols + 0.5) * cell;
        const py = (Math.floor(n / model.cols) + 0.5) * cell;
        if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py);
      }
      ctx.stroke();
    }
    ctx.lineWidth = 2;
    ctx.strokeStyle = palette.focus;
    for (const spot of [this.hover, this.cursor]) {
      if (spot) ctx.strokeRect(spot.col * cell + 1, spot.row * cell + 1, cell - 2, cell - 2);
    }
  }

  /** Draws what a Player.seek() reported: changed cells only, or everything after a rewind. */
  renderFrame(player, frame) {
    this.pathNodes = player.timeline?.path ?? null;
    this.revealed = player.timeline?.pathRevealed(player.step) ?? 0;
    if (frame.full) this.drawAll();
    else {
      this.drawNodes(frame.changed);
      this.drawOverlay();
    }
  }

  cellAt(clientX, clientY) {
    const rect = this.overlay.getBoundingClientRect();
    const col = Math.floor((clientX - rect.left) / this.cell);
    const row = Math.floor((clientY - rect.top) / this.cell);
    return this.model.inBounds(row, col) ? { row, col } : null;
  }
}
