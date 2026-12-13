/** requestAnimationFrame loop with a clamped delta so a backgrounded tab never causes a huge jump. */
export class Clock {
  #raf = 0;
  #last = 0;
  #tick;

  constructor(tick) { this.#tick = tick; }

  get running() { return this.#raf !== 0; }

  start() {
    if (this.running) return;
    this.#last = performance.now();
    const loop = (now) => {
      const dt = Math.min(100, now - this.#last);
      this.#last = now;
      this.#raf = requestAnimationFrame(loop); // before tick(): tick() may call stop()
      this.#tick(dt);
    };
    this.#raf = requestAnimationFrame(loop);
  }

  stop() {
    if (this.#raf) cancelAnimationFrame(this.#raf);
    this.#raf = 0;
  }
}

/** Slider position 0..100 -> steps per second, logarithmic from 2 to ~10,000. */
export const stepsPerSecond = (slider) => Math.max(1, Math.round(2 * 10 ** ((slider / 100) * 3.7)));
