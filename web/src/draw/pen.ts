// Le crayon : toutes les formes du site et du compagnon passent par ici.
// Une forme est une suite de points légèrement déplacés pour imiter un trait fait à la main.

export type Pt = readonly [number, number];
export interface Path {
  points: Pt[];
  closed: boolean;
}

export const INK = '#2c2a35';
export const PAPER = '#ffffff';

export function ellipse(cx: number, cy: number, rx: number, ry = rx, rot = 0): Path {
  const n = Math.max(12, Math.round((rx + ry) * 0.9));
  const points = Array.from({ length: n }, (_, i): Pt => {
    const a = (i / n) * Math.PI * 2 - Math.PI / 2;
    const x = Math.cos(a) * rx;
    const y = Math.sin(a) * ry;
    return [cx + x * Math.cos(rot) - y * Math.sin(rot), cy + x * Math.sin(rot) + y * Math.cos(rot)];
  });
  return { points, closed: true };
}

/** Courbe douce qui passe par tous les points (Catmull-Rom). */
export function curve(through: Pt[], closed = false): Path {
  const n = through.length;
  const at = (i: number): Pt => (closed ? through[(i + n) % n]! : through[Math.min(n - 1, Math.max(0, i))]!);
  const points: Pt[] = [];
  for (let i = 0; i < (closed ? n : n - 1); i++) {
    const [p0, p1, p2, p3] = [at(i - 1), at(i), at(i + 1), at(i + 2)];
    const steps = Math.max(2, Math.ceil(Math.hypot(p2[0] - p1[0], p2[1] - p1[1]) / 3));
    for (let s = 0; s < steps; s++) {
      const t = s / steps;
      const mix = (a: number, b: number, c: number, d: number) =>
        0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t);
      points.push([mix(p0[0], p1[0], p2[0], p3[0]), mix(p0[1], p1[1], p2[1], p3[1])]);
    }
  }
  if (!closed) points.push(at(n - 1));
  return { points, closed };
}

export const blob = (through: Pt[]): Path => curve(through, true);

/** Lignes droites : les coins restent des coins. */
export function poly(corners: Pt[], closed = true): Path {
  const points: Pt[] = [];
  const n = corners.length;
  for (let i = 0; i < (closed ? n : n - 1); i++) {
    const a = corners[i]!;
    const b = corners[(i + 1) % n]!;
    const steps = Math.max(1, Math.ceil(Math.hypot(b[0] - a[0], b[1] - a[1]) / 6));
    for (let s = 0; s < steps; s++) points.push([a[0] + ((b[0] - a[0]) * s) / steps, a[1] + ((b[1] - a[1]) * s) / steps]);
  }
  if (!closed) points.push(corners[n - 1]!);
  return { points, closed };
}

export function roundRect(x: number, y: number, w: number, h: number, r: number): Path {
  const corner = (cx: number, cy: number, from: number): Pt[] =>
    [0, 1, 2, 3].map((i): Pt => {
      const a = from + (i / 3) * (Math.PI / 2);
      return [cx + Math.cos(a) * r, cy + Math.sin(a) * r];
    });
  return poly([
    ...corner(x + r, y + r, Math.PI),
    ...corner(x + w - r, y + r, -Math.PI / 2),
    ...corner(x + w - r, y + h - r, 0),
    ...corner(x + r, y + h - r, Math.PI / 2),
  ]);
}

/** Un bras, une jambe : un trait épais dont on voit le contour. */
export function limb(a: Pt, bend: Pt, b: Pt, startWidth: number, endWidth = startWidth): Path {
  const left: Pt[] = [];
  const right: Pt[] = [];
  const n = 8;
  for (let i = 0; i <= n; i++) {
    const t = i / n;
    const u = 1 - t;
    const x = u * u * a[0] + 2 * u * t * bend[0] + t * t * b[0];
    const y = u * u * a[1] + 2 * u * t * bend[1] + t * t * b[1];
    const dx = 2 * u * (bend[0] - a[0]) + 2 * t * (b[0] - bend[0]);
    const dy = 2 * u * (bend[1] - a[1]) + 2 * t * (b[1] - bend[1]);
    const d = Math.hypot(dx, dy) || 1;
    const w = (startWidth + (endWidth - startWidth) * t) / 2;
    left.push([x - (dy / d) * w, y + (dx / d) * w]);
    right.unshift([x + (dy / d) * w, y - (dx / d) * w]);
  }
  return { points: [...left, ...right], closed: true };
}

function hash(n: number): number {
  let h = Math.imul(n ^ 0x9e3779b9, 0x85ebca6b);
  h = Math.imul(h ^ (h >>> 13), 0xc2b2ae35);
  return ((h ^ (h >>> 16)) >>> 0) / 0xffffffff;
}

/** Bruit doux entre -1 et 1. */
export function noise(seed: number, x: number): number {
  const i = Math.floor(x);
  const f = x - i;
  const s = f * f * (3 - 2 * f);
  const a = hash(seed * 7919 + i);
  const b = hash(seed * 7919 + i + 1);
  return (a + (b - a) * s) * 2 - 1;
}

export interface Style {
  fill?: string | undefined;
  stroke?: string | null | undefined;
  width?: number | undefined;
}

export interface PenOptions {
  /** Change le tremblement du trait : on alterne quelques valeurs pour que le dessin « vive ». */
  boil?: number;
  /** De 0 à 1 : le dessin apparaît trait par trait. */
  reveal?: number;
  /** Nombre total de formes, nécessaire quand reveal < 1 (voir countShapes). */
  total?: number;
  wobble?: number;
}

/** Même trait tremblé, mais en texte pour un <path> SVG. */
export function toSvg({ points, closed }: Path, seed: number, amount: number): string {
  const moved = points.map((p, i) => `${(p[0] + noise(seed, i / 2.5) * amount).toFixed(1)} ${(p[1] + noise(seed + 31, i / 2.5) * amount).toFixed(1)}`);
  return `M${moved.join('L')}${closed ? 'Z' : ''}`;
}

type Ctx = CanvasRenderingContext2D | OffscreenCanvasRenderingContext2D;

export class Pen {
  count = 0;
  /** Transparence appliquée à tout ce qui est dessiné ensuite. */
  alpha = 1;
  readonly boil: number;
  private readonly reveal: number;
  private readonly total: number;
  private readonly wobble: number;

  constructor(readonly ctx: Ctx, options: PenOptions = {}) {
    this.boil = options.boil ?? 0;
    this.reveal = options.reveal ?? 1;
    this.total = options.total ?? 1;
    this.wobble = options.wobble ?? 0.55;
    ctx.lineJoin = 'round';
    ctx.lineCap = 'round';
  }

  /** Faux tant que le crayon n'est pas arrivé à ce point du dessin. */
  get visible(): boolean {
    return this.reveal >= 1 || this.reveal * this.total >= this.count;
  }

  /** Avancement (0 à 1) de la prochaine forme, quand le dessin se fait sous nos yeux. */
  private next(): number {
    const index = this.count++;
    if (this.reveal >= 1) return 1;
    const overlap = 5;
    return Math.min(1, Math.max(0, (this.reveal * (this.total + overlap) - index) / overlap));
  }

  draw(path: Path, { fill, stroke = INK, width = 2.2 }: Style): void {
    const seed = this.count + 1;
    const progress = this.next();
    if (progress <= 0) return;
    const { ctx } = this;
    const { trace, length } = this.trace(path, seed + this.boil * 101);
    if (fill && progress > 0.5) {
      ctx.globalAlpha = this.alpha * Math.min(1, (progress - 0.5) * 2);
      ctx.fillStyle = fill;
      ctx.fill(trace);
    }
    if (!stroke) {
      ctx.globalAlpha = 1;
      return;
    }
    ctx.globalAlpha = this.alpha;
    ctx.strokeStyle = stroke;
    ctx.lineWidth = width;
    if (progress < 1) ctx.setLineDash([length * Math.min(1, progress * 1.4), length * 2]);
    ctx.stroke(trace);
    // Un second passage, plus léger et un peu à côté, comme un crayon qui repasse.
    ctx.globalAlpha = this.alpha * 0.35;
    ctx.lineWidth = width * 0.55;
    ctx.stroke(this.trace(path, seed + 5003 + this.boil * 101, 2).trace);
    ctx.globalAlpha = 1;
    ctx.setLineDash([]);
  }

  /** Dessine des détails (rayures, boutons…) qui ne débordent pas de la forme. */
  inside(path: Path, details: () => void): void {
    this.ctx.save();
    this.ctx.clip(this.trace(path, 0, 0).trace);
    details();
    this.ctx.restore();
  }

  image(source: CanvasImageSource, x: number, y: number, w: number, h: number): void {
    const progress = this.next();
    this.ctx.globalAlpha = progress;
    if (progress > 0) this.ctx.drawImage(source, x, y, w, h);
    this.ctx.globalAlpha = 1;
  }

  at(x: number, y: number, rot: number, scaleX: number, scaleY: number, content: () => void): void {
    this.ctx.save();
    this.ctx.translate(x, y);
    this.ctx.rotate(rot);
    this.ctx.scale(scaleX, scaleY);
    content();
    this.ctx.restore();
  }

  private trace({ points, closed }: Path, seed: number, strength = 1): { trace: Path2D; length: number } {
    const amount = this.wobble * strength;
    const trace = new Path2D();
    let length = 0;
    let travelled = 0;
    let previous: Pt | null = null;
    const moved = points.map((p, i): Pt => {
      const before = points[i - 1];
      if (before) travelled += Math.hypot(p[0] - before[0], p[1] - before[1]);
      return [p[0] + noise(seed, travelled / 9) * amount, p[1] + noise(seed + 31, travelled / 9) * amount];
    });
    for (const p of moved) {
      if (previous) {
        trace.lineTo(p[0], p[1]);
        length += Math.hypot(p[0] - previous[0], p[1] - previous[1]);
      } else {
        trace.moveTo(p[0], p[1]);
      }
      previous = p;
    }
    if (closed) trace.closePath();
    return { trace, length: length + 10 };
  }
}
