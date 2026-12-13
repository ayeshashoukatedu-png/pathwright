import { WALL, DEFAULT_WEIGHT } from '../engine/protocol.js';

/** Authoritative editable grid. The engine receives a copy of `cells` on every run. */
export class GridModel {
  constructor(rows, cols) {
    this.rows = rows;
    this.cols = cols;
    this.cells = new Uint8Array(rows * cols).fill(DEFAULT_WEIGHT);
    this.start = { row: Math.floor(rows / 2), col: Math.floor(cols / 4) };
    this.goal = { row: Math.floor(rows / 2), col: Math.floor((3 * cols) / 4) };
  }

  index(row, col) { return row * this.cols + col; }
  inBounds(row, col) { return row >= 0 && col >= 0 && row < this.rows && col < this.cols; }
  weightAt(row, col) { return this.cells[this.index(row, col)]; }
  isWall(row, col) { return this.weightAt(row, col) === WALL; }
  isStart(row, col) { return this.start.row === row && this.start.col === col; }
  isGoal(row, col) { return this.goal.row === row && this.goal.col === col; }
  isEndpoint(row, col) { return this.isStart(row, col) || this.isGoal(row, col); }

  /** Returns true when the cell changed. Endpoints are never overwritten. */
  setCell(row, col, weight) {
    if (!this.inBounds(row, col) || this.isEndpoint(row, col)) return false;
    const i = this.index(row, col);
    if (this.cells[i] === weight) return false;
    this.cells[i] = weight;
    return true;
  }

  moveEndpoint(which, row, col) {
    if (!this.inBounds(row, col) || this.isWall(row, col)) return false;
    const other = which === 'start' ? this.goal : this.start;
    if (other.row === row && other.col === col) return false;
    this[which] = { row, col };
    return true;
  }

  resize(rows, cols) {
    const next = new Uint8Array(rows * cols).fill(DEFAULT_WEIGHT);
    for (let r = 0; r < Math.min(rows, this.rows); r++)
      for (let c = 0; c < Math.min(cols, this.cols); c++) next[r * cols + c] = this.cells[this.index(r, c)];
    this.rows = rows;
    this.cols = cols;
    this.cells = next;
    this.start = this.#clamp(this.start);
    this.goal = this.#clamp(this.goal);
    if (this.isEndpoint(this.goal.row, this.goal.col) && this.start.row === this.goal.row && this.start.col === this.goal.col) {
      this.goal = { row: Math.min(rows - 1, this.start.row + 1), col: this.start.col };
    }
    this.snapEndpoints();
  }

  clearWalls() { this.cells.forEach((w, i) => { if (w === WALL) this.cells[i] = DEFAULT_WEIGHT; }); }
  clearWeights() { this.cells.forEach((w, i) => { if (w > DEFAULT_WEIGHT) this.cells[i] = DEFAULT_WEIGHT; }); }
  clearAll() { this.cells.fill(DEFAULT_WEIGHT); }

  replaceCells(cells) {
    this.cells = Uint8Array.from(cells);
    this.snapEndpoints();
  }

  /** After generation, move any endpoint sitting on a wall to the nearest open cell. */
  snapEndpoints() {
    this.start = this.#nearestOpen(this.start, null);
    this.goal = this.#nearestOpen(this.goal, this.start);
  }

  #clamp({ row, col }) {
    return { row: Math.min(this.rows - 1, row), col: Math.min(this.cols - 1, col) };
  }

  #nearestOpen(point, avoid) {
    let best = null;
    let bestDistance = Infinity;
    for (let r = 0; r < this.rows; r++) {
      for (let c = 0; c < this.cols; c++) {
        if (this.cells[this.index(r, c)] === WALL) continue;
        if (avoid && avoid.row === r && avoid.col === c) continue;
        const d = (r - point.row) ** 2 + (c - point.col) ** 2;
        if (d < bestDistance) { bestDistance = d; best = { row: r, col: c }; }
      }
    }
    return best ?? point;
  }
}
