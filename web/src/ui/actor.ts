// Un compagnon dans la page : une vignette immobile, ou un vrai compagnon vivant sur sa barre des tâches.
import { type Ask, type Life, type Nature, Puppet, type Snack, type Species, type Still, type World, calmWorld, phrase } from '../engine/engine';
import { lang } from '../i18n';
import type { Look } from '../look';
import { h } from './dom';
import { PANE_LOW, type Pane } from './pane';
import { sketch } from './sketch';

export const reducedMotion = matchMedia('(prefers-reduced-motion: reduce)');
export const density = (): number => Math.min(2, devicePixelRatio || 1);
const REVEAL_MS = 1500;

const visible = new WeakMap<Element, (on: boolean) => void>();
const observer = new IntersectionObserver((entries) => {
  for (const entry of entries) visible.get(entry.target)?.(entry.isIntersecting);
}, { rootMargin: '100px' });
/** Prévient quand cet élément entre dans la page visible, et quand il en sort. */
export function watch(el: Element, seen: (on: boolean) => void): void {
  visible.set(el, seen);
  observer.observe(el);
}

/** La souris, où qu'elle soit dans la page : il la suit des yeux. */
let pointer: { x: number; y: number } | null = null;
addEventListener('pointermove', (e) => (pointer = { x: e.clientX, y: e.clientY }), { passive: true });

// ————— Vignette —————

/** Ce que montre une vignette, en unités de dessin. */
const VIEWS = {
  sitting: { still: 'sitting', width: 132, height: 162, ground: 135 },
  happy: { still: 'happy', width: 132, height: 162, ground: 135 },
  standing: { still: 'standing', width: 132, height: 176, ground: 160 },
  head: { still: 'head', width: 112, height: 112, ground: 66 },
  // De plus près, pour choisir des vêtements.
  torso: { still: 'sitting', width: 94, height: 94, ground: 68 },
  legs: { still: 'standing', width: 94, height: 94, ground: 78 },
} satisfies Record<string, { still: Still; width: number; height: number; ground: number }>;
export type View = keyof typeof VIEWS;

export class Thumb {
  readonly canvas = h('canvas', { class: 'pet', 'aria-hidden': 'true' });
  private readonly puppet: Puppet;
  private readonly frame: (typeof VIEWS)[View];
  private running = 0;
  private stale = true;

  constructor(look: Look, view: View = 'sitting') {
    this.puppet = new Puppet(look);
    this.frame = VIEWS[view];
    this.canvas.classList.add(view);
    watch(this.canvas, (on) => on && this.stale && this.still());
    new ResizeObserver(() => this.still()).observe(this.canvas);
  }
  setLook(look: Look): void {
    this.puppet.setLook(look);
    this.stale = true;
    if (this.canvas.isConnected) this.still();
  }
  /** Il salue quand on s'approche. */
  wake(on: boolean): void {
    cancelAnimationFrame(this.running);
    if (!on || reducedMotion.matches) return this.still();
    const start = performance.now() / 1000;
    const world = (): World => ({ ...calmWorld(), home: 500 });
    this.puppet.wake('lively', 1, world());
    this.puppet.ask('hello');
    let last = 0;
    const step = () => {
      this.running = requestAnimationFrame(step);
      const now = performance.now() / 1000;
      if (now - last < 1 / 75) return;
      last = now;
      this.puppet.update(world());
      if (now - start > 2.3) this.puppet.ask('hello');
      this.paint((w, hgt, k, ox, oy) => this.puppet.draw(w, hgt, k, ox, oy));
    };
    step();
  }
  private still(): void {
    this.paint((w, hgt, k, ox, oy) => this.puppet.still(this.frame.still, w, hgt, k, ox, oy));
  }
  private paint(draw: (w: number, h: number, k: number, ox: number, oy: number) => ImageData): void {
    const { canvas, frame } = this;
    const k = (canvas.clientWidth * density()) / frame.width;
    if (!k) return;
    this.stale = false;
    const [w, hgt] = [Math.round(frame.width * k), Math.round(frame.height * k)];
    if (canvas.width !== w || canvas.height !== hgt) Object.assign(canvas, { width: w, height: hgt });
    canvas.getContext('2d')!.putImageData(draw(w, hgt, k, w / 2, frame.ground * k), 0, 0);
  }
}

// ————— Scène —————

interface Options {
  look: Look;
  nature?: Nature;
  /** Se dessine trait par trait avant de saluer. */
  reveal?: boolean;
  /** Pixels par unité de dessin, s'il y a la place. */
  zoom?: number;
  /** Où il s'assoit, en fraction de la largeur. */
  home?: number;
  /** Une petite fenêtre où grimper. */
  pane?: Pane;
  label: string;
}

/** Les marges du dessin autour de lui, en unités : de quoi sauter, jongler, et porter une licorne sur la tête. */
const CELL = { left: 118, right: 118, top: 206, bottom: 32 };
/** Ici, tout est permis : les surprises de l'album se gagnent dans l'application. */
const MEMORY = 'r=100;';
const BAR = 43; // épaisseur de la barre sous ses fesses, en pixels

/** Un compagnon vivant, avec sa barre. On le touche, on le lance, on lui parle. */
export class Stage {
  readonly el: HTMLElement;
  /** Ce qu'on force dans son petit monde : la nuit, la neige, une batterie vide… */
  readonly world: Partial<World> = {};
  onLife: ((life: Life) => void) | undefined;
  private readonly canvas = h('canvas', { class: 'stage-pet' });
  private readonly bubble = h('p', { class: 'says', role: 'status' });
  private readonly puppet: Puppet;
  private nature: Nature;
  private readonly seed = Math.floor(Math.random() * 1e6) + 1;
  private zoom = 1;
  private readonly wanted: number;
  private life: Life | null = null;
  private home = 0;
  private readonly homePart: number;
  private frame = 0;
  private last = 0;
  private shown = false;
  private revealStart: number | null = null;
  private awayUntil = 0;
  private quietAt = 0;
  private turn = 0;
  private activeUntil = 0;
  private painted = [0, 0, 0, 0];
  private readonly pane: Pane | undefined;

  constructor({ look, nature = 'lively', reveal = false, zoom = 1.5, home = 0.5, pane, label }: Options) {
    this.puppet = new Puppet(look);
    this.nature = nature;
    this.wanted = zoom;
    this.homePart = home;
    this.pane = pane;
    const touch = h('button', { class: 'stage-touch', type: 'button', 'aria-label': label, onclick: (e: MouseEvent) => e.detail === 0 && this.tap() });
    this.el = h('div', { class: 'stage' }, pane?.el, touch, this.canvas, this.bubble);
    if (reveal && !reducedMotion.matches) this.revealStart = -1;
    this.canvas.addEventListener('pointerdown', (e) => this.down(e));
    this.canvas.addEventListener('pointermove', (e) => this.moved(e));
    this.canvas.addEventListener('pointerleave', () => (this.canvas.style.cursor = ''));
    for (const end of ['pointerup', 'pointercancel'] as const) this.canvas.addEventListener(end, () => this.up());
    // Sur un écran tactile, glisser le compagnon ne fait pas défiler la page ; glisser à côté, oui.
    this.canvas.addEventListener('touchstart', (e) => {
      const finger = e.touches[0]!;
      if (this.touches(this.at(finger)) || this.pane?.under(this.pixel(finger))) e.preventDefault();
    }, { passive: false });
    watch(this.el, (on) => {
      this.shown = on;
      if (on) this.loop();
    });
    new ResizeObserver(() => this.resize()).observe(this.el);
  }

  setLook(look: Look): void {
    this.puppet.setLook(look);
    this.wakeUp();
  }
  setNature(nature: Nature): void {
    this.nature = nature;
    if (this.life) this.puppet.wake(nature, this.seed, this.now(), MEMORY);
    this.puppet.ask('hello');
    this.wakeUp();
  }
  ask(what: Ask): void {
    this.back();
    this.puppet.ask(what);
    this.wakeUp();
  }
  feed(snack: Snack): void {
    this.back();
    this.puppet.feed(snack);
    this.wakeUp();
  }
  adopt(species: Species): void {
    this.back();
    this.puppet.adopt(species);
    this.puppet.dressPet();
    this.wakeUp();
  }
  tap(): void {
    if (!this.life) return;
    this.puppet.press(this.life.x, -40);
    this.puppet.release();
    this.wakeUp();
  }
  /** Comme si on quittait l'ordinateur ; bouger la souris après `grace` secondes le fait revenir. */
  leaveAlone(grace: number, onBack: () => void): void {
    this.awayUntil = performance.now() + grace * 1000;
    this.world.idle = 200;
    const returned = () => {
      if (performance.now() < this.awayUntil || !this.awayUntil) return;
      this.back();
      removeEventListener('pointermove', returned);
      removeEventListener('pointerdown', returned);
      onBack();
    };
    addEventListener('pointermove', returned);
    addEventListener('pointerdown', returned);
    this.wakeUp(600);
  }
  private back(): void {
    this.awayUntil = 0;
    delete this.world.idle;
  }

  private wakeUp(seconds = 5): void {
    this.activeUntil = performance.now() + seconds * 1000;
    this.loop();
  }
  private get ground(): number {
    return this.el.clientHeight - BAR;
  }
  private resize(): void {
    const { clientWidth: w, clientHeight: hgt } = this.el;
    if (!w || !hgt) return;
    Object.assign(this.canvas, { width: Math.round(w * density()), height: Math.round(hgt * density()) });
    // Debout, avec un chapeau et une bulle au-dessus, il doit tenir dans la scène, même assis sur sa fenêtre.
    this.zoom = Math.min(this.wanted, (hgt - BAR - 36) / (142 + (this.pane ? PANE_LOW : 0)));
    this.pane?.fit(w, this.ground, this.zoom);
    this.home = (w / this.zoom) * this.homePart;
    this.painted = [0, 0, 0, 0];
    if (!this.life && this.revealStart === null) this.start();
    this.wakeUp(0.2);
  }
  private start(): void {
    this.puppet.wake(this.nature, this.seed, this.now(), MEMORY);
    if (reducedMotion.matches) this.puppet.ask('hello');
    this.life = this.puppet.update(this.now());
  }
  private now(): World {
    const box = pointer && this.el.getBoundingClientRect();
    return {
      ...calmWorld(),
      right: this.el.clientWidth / this.zoom,
      home: this.home,
      cursor: box && { x: (pointer!.x - box.left) / this.zoom, y: (pointer!.y - box.top - this.ground) / this.zoom },
      ledge: this.pane?.ledge,
      ...this.world,
    };
  }
  private pixel(e: { clientX: number; clientY: number }): { x: number; y: number } {
    const box = this.el.getBoundingClientRect();
    return { x: e.clientX - box.left, y: e.clientY - box.top };
  }

  private at(e: { clientX: number; clientY: number }): { x: number; y: number } {
    const { x, y } = this.pixel(e);
    return { x: x / this.zoom, y: (y - this.ground) / this.zoom };
  }
  private touches({ x, y }: { x: number; y: number }): boolean {
    if (!this.life || this.life.sunk > 60) return false;
    const { height, pet } = this.life;
    const [side, up] = [x - this.life.x, -y - height];
    const onPet = pet && Math.abs(side - pet.x) < 22 && up > pet.y - 5 && up < pet.y + 50;
    return onPet || (Math.abs(side) < 46 && up > -30 && up < 125);
  }
  private down(e: PointerEvent): void {
    const at = this.at(e);
    if (e.button !== 0) return;
    if (!this.touches(at)) {
      if (this.pane?.grab(this.pixel(e))) this.canvas.setPointerCapture(e.pointerId);
      return;
    }
    this.canvas.setPointerCapture(e.pointerId);
    this.puppet.press(at.x, at.y);
    this.held = true;
    this.wakeUp();
  }
  private held = false;
  private moved(e: PointerEvent): void {
    const at = this.at(e);
    if (this.pane?.held) {
      this.pane.drag(this.pixel(e));
      return this.wakeUp();
    }
    const over = this.touches(at);
    this.canvas.style.cursor = this.held ? 'grabbing' : over || this.pane?.under(this.pixel(e)) ? 'grab' : '';
    if (!this.held && !over) return;
    this.puppet.move(at.x, at.y);
    this.wakeUp();
  }
  private up(): void {
    this.pane?.drop();
    if (!this.held) return;
    this.held = false;
    this.puppet.release();
    this.wakeUp();
  }

  private cost = 0;
  private loop(): void {
    cancelAnimationFrame(this.frame);
    const step = (now: number) => {
      if (!this.shown || !this.el.isConnected) return;
      // Avec « moins d'animations », il ne bouge que lorsqu'on s'occupe de lui.
      if (reducedMotion.matches && now > this.activeUntil) return;
      this.frame = requestAnimationFrame(step);
      // Un appareil lent dessine une image sur deux, régulièrement, plutôt que d'en sauter au hasard.
      if (now - this.last < (this.cost > 11 ? 30 : 1000 / 75)) return;
      this.last = now;
      const before = performance.now();
      this.tick(now);
      this.cost += (performance.now() - before - this.cost) / 20;
    };
    this.frame = requestAnimationFrame(step);
  }
  private tick(now: number): void {
    if (!this.el.clientWidth) return;
    if (this.revealStart !== null) {
      if (this.revealStart < 0) this.revealStart = now;
      const amount = (now - this.revealStart) / REVEAL_MS;
      if (amount < 1) return this.paint(this.home, 0, (w, hgt, k, ox, oy) => this.puppet.still('sitting', w, hgt, k, ox, oy, amount));
      this.revealStart = null;
      this.start();
      this.puppet.ask('hello');
    }
    if (!this.life) return;
    const life = (this.life = this.puppet.update(this.now()));
    if (life.moved) this.home = life.x;
    this.paint(life.x, life.height, (w, hgt, k, ox, oy) => this.puppet.draw(w, hgt, k, ox, oy));
    this.talk(life, now);
    this.tell(life);
    this.onLife?.(life);
  }
  /** Ne redessine que la case autour de lui. */
  private paint(x: number, height: number, draw: (w: number, h: number, k: number, ox: number, oy: number) => ImageData): void {
    const ctx = this.canvas.getContext('2d')!;
    const k = this.zoom * density();
    ctx.clearRect(this.painted[0]!, this.painted[1]!, this.painted[2]!, this.painted[3]!);
    const [w, hgt] = [Math.ceil((CELL.left + CELL.right) * k), Math.ceil((CELL.top + CELL.bottom) * k)];
    // L'image se pose sur un pixel entier ; le reste se rattrape dans le dessin, pour qu'une marche lente reste fluide.
    const [exactLeft, exactTop] = [(x - CELL.left) * k, this.ground * density() - (height + CELL.top) * k];
    const [left, top] = [Math.floor(exactLeft), Math.floor(exactTop)];
    if (left > this.canvas.width || left + w < 0) return;
    ctx.putImageData(draw(w, hgt, k, CELL.left * k + exactLeft - left, CELL.top * k + exactTop - top), left, top);
    this.painted = [left, top, w, hgt];
  }
  /** Ce qu'il fait, écrit sur la scène : les essais le lisent. */
  private tell({ doing, height, pet }: Life): void {
    const { dataset } = this.el;
    const now = { doing, perched: String(height > PANE_LOW / 2), pet: String(pet !== null) };
    for (const key of ['doing', 'perched', 'pet'] as const) if (dataset[key] !== now[key]) dataset[key] = now[key];
  }
  private talk(life: Life, now: number): void {
    if (life.says) {
      this.bubble.textContent = phrase(life.says, lang === 'fr', this.turn++);
      this.bubble.classList.add('on');
      this.quietAt = now + 2600;
    } else if (now > this.quietAt) this.bubble.classList.remove('on');
    const half = this.bubble.offsetWidth / 2 + 6;
    const x = Math.min(this.el.clientWidth - half, Math.max(half, life.x * this.zoom));
    const top = Math.max(this.bubble.offsetHeight + 4, this.ground - (life.height + (life.asleep ? 84 : 138)) * this.zoom);
    this.bubble.style.transform = `translate(${x}px, ${top}px) translate(-50%, -100%)`;
  }
}

/** La scène posée sur une barre dessinée à la main. */
export function onBar(stage: Stage, ...content: Node[]): HTMLElement {
  return h('div', { class: 'ledge' }, sketch(h('div', { class: 'taskbar' }, ...content), { radius: 10 }), stage.el);
}
