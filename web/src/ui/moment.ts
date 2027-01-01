// Un instant de sa vie, dessiné : immobile, il s'anime quand on s'approche.
import type { Story } from '../data/moments';
import { density, reducedMotion } from './actor';
import { h } from './dom';

const VIEW = { width: 190, height: 168, ground: 138 };

export class Moment {
  readonly canvas = h('canvas', { class: 'moment-pet', 'aria-hidden': 'true' });
  private running = 0;
  private ready = false;

  constructor(private readonly story: Story) {
    new ResizeObserver(() => this.paint()).observe(this.canvas);
  }
  play(on: boolean): void {
    cancelAnimationFrame(this.running);
    if (!on) return;
    if (!this.ready) this.ready = this.story.reach();
    else this.story.again();
    this.paint();
    if (reducedMotion.matches) return;
    let last = performance.now();
    const step = (now: number): void => {
      this.running = requestAnimationFrame(step);
      if (now - last < 1000 / 75) return;
      this.story.live(Math.min(0.1, (now - last) / 1000));
      last = now;
      this.paint();
    };
    this.running = requestAnimationFrame(step);
  }
  private paint(): void {
    const k = (this.canvas.clientWidth * density()) / VIEW.width;
    if (!k || !this.ready) return;
    const [w, hgt] = [Math.round(VIEW.width * k), Math.round(VIEW.height * k)];
    if (this.canvas.width !== w || this.canvas.height !== hgt) Object.assign(this.canvas, { width: w, height: hgt });
    this.canvas.getContext('2d')!.putImageData(this.story.puppet.draw(w, hgt, k, w / 2, VIEW.ground * k), 0, 0);
  }
}
