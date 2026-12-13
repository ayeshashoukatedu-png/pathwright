// Dependency-free SVG bar chart. Colours come from CSS classes so themes apply automatically;
// every bar also carries a text label so meaning never depends on colour alone.
const NS = 'http://www.w3.org/2000/svg';
const el = (name, attrs = {}, text) => {
  const node = document.createElementNS(NS, name);
  for (const [k, v] of Object.entries(attrs)) node.setAttribute(k, v);
  if (text !== undefined) node.textContent = text;
  return node;
};

/** Rounds up to a 1/2/5 x 10^n tick so axes read cleanly. */
export function niceMax(value) {
  if (!(value > 0)) return 1;
  const exp = Math.floor(Math.log10(value));
  const base = 10 ** exp;
  for (const m of [1, 2, 5, 10]) if (value <= m * base) return m * base;
  return 10 * base;
}

export function formatNumber(v, digits = 0) {
  return Number(v).toLocaleString(undefined, { maximumFractionDigits: digits, minimumFractionDigits: digits });
}

/**
 * bars: [{ label, value, low?, high?, key }] ; low/high draw an interquartile whisker.
 * Returns the <svg> so callers can append it.
 */
export function barChart({ title, unit, bars, digits = 0, width = 320, height = 190 }) {
  const margin = { top: 28, right: 12, bottom: 34, left: 12 };
  const innerW = width - margin.left - margin.right;
  const innerH = height - margin.top - margin.bottom;
  const max = niceMax(Math.max(...bars.map((b) => b.high ?? b.value), 0));
  const slot = innerW / bars.length;
  const barW = Math.min(46, slot * 0.58);
  const svg = el('svg', { viewBox: `0 0 ${width} ${height}`, role: 'img', 'aria-label': `${title}${unit ? ` (${unit})` : ''}`, class: 'chart' });
  svg.append(el('text', { x: margin.left, y: 14, class: 'chart-title' }, title + (unit ? ` · ${unit}` : '')));
  svg.append(el('line', { x1: margin.left, x2: width - margin.right, y1: margin.top + innerH, y2: margin.top + innerH, class: 'chart-axis' }));
  const y = (v) => margin.top + innerH - (v / max) * innerH;

  bars.forEach((b, i) => {
    const cx = margin.left + slot * i + slot / 2;
    const top = y(b.value);
    svg.append(el('rect', { x: cx - barW / 2, y: top, width: barW, height: Math.max(1, margin.top + innerH - top), rx: 2, class: `bar bar-${b.key}` }));
    if (b.low !== undefined && b.high !== undefined) {
      svg.append(el('line', { x1: cx, x2: cx, y1: y(b.low), y2: y(b.high), class: 'whisker' }));
      for (const edge of [b.low, b.high]) svg.append(el('line', { x1: cx - 5, x2: cx + 5, y1: y(edge), y2: y(edge), class: 'whisker' }));
    }
    const labelY = Math.max(margin.top + 9, y(b.high ?? b.value) - 5);
    svg.append(el('text', { x: cx, y: labelY, 'text-anchor': 'middle', class: 'chart-value' }, formatNumber(b.value, digits)));
    svg.append(el('text', { x: cx, y: height - 14, 'text-anchor': 'middle', class: 'chart-label' }, b.label));
  });
  return svg;
}
