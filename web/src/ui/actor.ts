// Un compagnon vivant dans la page. Même humeur que dans companion/src/core/behavior.cpp.
import { CELL, countShapes, drawFigure } from '../draw/figure';
import type { Look } from '../draw/look';
import { type AnimName, animMs, poseAt } from '../draw/pose';
import { boilAt } from '../exe/render';
import { Caress } from './caress';

export const reducedMotion = matchMedia('(prefers-reduced-motion: reduce)');
const REVEAL_MS = 1500;

interface Options {
  /** Se dessine trait par trait avant de saluer. */
  reveal?: boolean;
  /** Reste immobile tant qu'on ne passe pas dessus. */
  still?: boolean;
  /** Râle quand on clique. */
  clickable?: boolean;
  look: Look;
}

const visible = new WeakMap<Element, Actor>();
const observer = new IntersectionObserver((entries) => {
  for (const entry of entries) visible.get(entry.target)?.onScreen(entry.isIntersecting);
}, { rootMargin: '100px' });

export class Actor {
  readonly canvas = document.createElement('canvas');
  onGone: (() => void) | undefined;
  private look: Look;
  private anim: AnimName = 'idle';
  private start = 0;
  private revealStart: number | null = null;
  private shapes = 0;
  private frame = 0;
  private shown = false;
  private readonly still: boolean;
  private awake: boolean;
  private clicks: number[] = [];
  private readonly stroke = new Caress();
  private touched = performance.now();
  private drawn = '';

  constructor({ look, reveal = false, still = false, clickable = false }: Options) {
    this.look = look;
    this.still = still;
    this.awake = !still;
    this.canvas.className = 'pet';
    this.canvas.setAttribute('aria-hidden', 'true');
    if (reveal && !reducedMotion.matches) this.sketchIn();
    if (clickable) {
      this.canvas.classList.add('clickable');
      this.canvas.addEventListener('click', () => this.click());
      this.canvas.addEventListener('pointermove', (e) => this.caress(e));
    }
    visible.set(this.canvas, this);
    observer.observe(this.canvas);
    new ResizeObserver(() => {
      this.drawn = '';
      this.tick(performance.now(), true);
    }).observe(this.canvas);
  }

  setLook(look: Look): void {
    this.look = look;
    this.drawn = '';
    this.tick(performance.now(), true);
  }

  sketchIn(): void {
    this.shapes = countShapes(this.look, poseAt('idle', 0));
    this.revealStart = performance.now();
  }

  play(anim: AnimName): void {
    this.revealStart = null;
    this.anim = anim;
    this.start = performance.now();
    this.loop();
  }

  click(): void {
    const now = performance.now();
    this.touched = now;
    if (this.anim === 'bye' || this.anim === 'sulk' || this.revealStart !== null) return;
    this.clicks = [...this.clicks.filter((c) => now - c < 3000), now];
    const sulk = this.clicks.length >= 3;
    if (sulk) this.clicks = [];
    this.play(sulk ? 'sulk' : 'annoyed');
  }

  /** Passer et repasser la souris dessus le réjouit, et le console s'il boudait. */
  caress(e: PointerEvent): void {
    if (e.buttons || !this.stroke.move((e.offsetX / this.canvas.clientWidth) * CELL.width, performance.now())) return;
    if (this.revealStart !== null || !['idle', 'blink', 'look', 'sulk'].includes(this.anim)) return;
    this.touched = performance.now();
    this.clicks = [];
    this.play('happy');
  }

  /** Anime une vignette immobile (survol) ou la fige. */
  wake(on: boolean): void {
    if (!this.still) return;
    this.awake = on;
    if (on) {
      this.play('hello');
      this.start -= animMs('hello') * 0.28; // déjà assis : on passe directement au salut
    } else {
      this.anim = 'idle';
      this.tick(performance.now(), true);
    }
  }

  onScreen(on: boolean): void {
    this.shown = on;
    if (on) this.loop();
  }

  private loop(): void {
    cancelAnimationFrame(this.frame);
    if (!this.shown || !this.canvas.isConnected) return;
    const step = (now: number) => {
      this.tick(now);
      if (this.shown && this.awake && this.canvas.isConnected) this.frame = requestAnimationFrame(step);
    };
    this.frame = requestAnimationFrame(step);
  }

  private tick(now: number, force = false): void {
    let reveal = 1;
    if (this.revealStart !== null) {
      reveal = (now - this.revealStart) / REVEAL_MS;
      if (reveal >= 1) {
        reveal = 1;
        this.revealStart = null;
        this.anim = 'hello';
        this.start = now - animMs('hello') * 0.28;
      }
    }
    let t = (now - this.start) / animMs(this.anim);
    if (this.revealStart !== null || (this.still && !this.awake) || (reducedMotion.matches && this.anim === 'idle')) t = 0;
    if (t >= 1) {
      this.next(now);
      t = 0;
    }
    const boil = reveal < 1 || reducedMotion.matches || (this.still && !this.awake) ? 0 : boilAt((now - this.start) / 1000);
    const key = `${this.anim}${t.toFixed(3)}${reveal}${boil}`;
    if (!force && key === this.drawn) return;
    this.drawn = key;
    this.draw(t, reveal, boil);
  }

  private next(now: number): void {
    this.start = now;
    switch (this.anim) {
      case 'idle': case 'blink': case 'look': {
        if (now - this.touched > 45_000) {
          this.anim = 'doze';
          return;
        }
        const dice = Math.random() * 8;
        this.anim = dice < 1.5 ? 'look' : dice < 4.5 ? 'blink' : 'idle';
        return;
      }
      case 'doze': this.anim = 'sleep'; return;
      case 'sleep':
        if (now - this.touched > 57_000) {
          this.anim = 'wake';
          this.touched = now;
        }
        return;
      case 'bye':
        this.start = now - animMs('bye') + 1;
        this.onGone?.();
        return;
      default: this.anim = 'idle';
    }
  }

  private draw(t: number, reveal: number, boil: number): void {
    const { canvas } = this;
    const k = Math.min(3, devicePixelRatio || 1) * (canvas.clientWidth / CELL.width);
    if (!k) return;
    const w = Math.round(CELL.width * k);
    const h = Math.round(CELL.height * k);
    if (canvas.width !== w || canvas.height !== h) {
      canvas.width = w;
      canvas.height = h;
    }
    const ctx = canvas.getContext('2d')!;
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, w, h);
    ctx.scale(k, k);
    drawFigure(ctx, this.look, poseAt(this.anim, Math.min(t, 0.9999)), { boil, reveal, total: this.shapes });
  }
}
