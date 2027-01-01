// Une petite fenêtre dessinée, comme celles de Windows : on la déplace, et il peut grimper dessus.
import { h } from './dom';
import { sketch } from './sketch';

interface Point { x: number; y: number }
/** À quelle hauteur est le haut de la fenêtre, en unités de dessin : de quoi laisser pendre ses jambes, sans cacher sa tête. */
export const PANE_LOW = 74;
const EDGE = 10; // il s'assoit un peu sous le trait du haut, en pixels
const BAR_EDGE = 11; // la barre commence un peu au-dessus de l'endroit où il s'assoit
const MARGIN = 8;

export class Pane {
  readonly el: HTMLElement;
  private x = -1;
  private y = 0;
  private width = 0;
  private area = { width: 0, ground: 0, zoom: 1 };
  private grip: Point | null = null;

  constructor(text: string, private readonly start: number) {
    this.el = sketch(h('div', { class: 'pane', 'aria-hidden': 'true' }, h('span', { class: 'pane-bar' }, h('i'), h('i'), h('i')), h('span', { class: 'pane-page' }, text)), { radius: 9 });
  }

  /** La scène a changé de taille. */
  fit(width: number, ground: number, zoom: number): void {
    const before = this.area.width;
    this.area = { width, ground, zoom };
    this.width = this.el.offsetWidth;
    this.el.style.height = `${PANE_LOW * zoom - BAR_EDGE}px`;
    this.move(this.x < 0 ? this.start * width : this.x * (width / before), this.y || Infinity);
  }
  under({ x, y }: Point): boolean {
    return x > this.x && x < this.x + this.width && y > this.y && y < this.y + this.el.offsetHeight;
  }
  grab(at: Point): boolean {
    if (!this.under(at)) return false;
    this.grip = { x: at.x - this.x, y: at.y - this.y };
    return true;
  }
  get held(): boolean {
    return this.grip !== null;
  }
  drag(at: Point): void {
    if (this.grip) this.move(at.x - this.grip.x, at.y - this.grip.y);
  }
  drop(): void {
    this.grip = null;
  }
  private move(x: number, y: number): void {
    const { width, ground, zoom } = this.area;
    this.x = Math.max(MARGIN, Math.min(width - this.width - MARGIN, x));
    // Assez haute pour lui, mais jamais au point de lui couper la tête.
    this.y = Math.max(Math.min(ground - 142 * zoom, ground - PANE_LOW * zoom), Math.min(ground - PANE_LOW * zoom, y));
    this.el.style.transform = `translate(${this.x}px, ${this.y}px)`;
  }
  /** Le dessus de la fenêtre, pour le moteur. */
  get ledge(): { left: number; right: number; height: number; wall: boolean } {
    const { ground, zoom } = this.area;
    return { left: this.x / zoom, right: (this.x + this.width) / zoom, height: (ground - this.y - EDGE) / zoom, wall: this.y + this.el.offsetHeight > ground - 30 * zoom };
  }
}
