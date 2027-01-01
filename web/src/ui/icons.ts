// Pictogrammes dessinés avec le même crayon que les compagnons.
import { INK, Pen, blob, curve, ellipse, poly, roundRect } from '../draw/pen';

const icons = {
  photo(p: Pen, c: string) {
    p.at(50, 48, -0.06, 1, 1, () => {
      p.draw(roundRect(-34, -30, 68, 62, 4), { fill: '#ffffff' });
      p.draw(roundRect(-27, -23, 54, 40, 2), { fill: c });
      p.draw(ellipse(0, -5, 10), { fill: '#ffffff' });
      p.draw(blob([[-16, 16], [-12, 7], [0, 5], [12, 7], [16, 16]]), { fill: '#ffffff' });
    });
  },
  gallery(p: Pen, c: string) {
    p.draw(roundRect(24, 14, 62, 50, 5), { fill: '#ffffff' });
    p.draw(roundRect(14, 26, 64, 54, 5), { fill: c });
    p.draw(ellipse(32, 42, 6), { fill: '#ffd23e' });
    p.draw(poly([[18, 76], [38, 54], [50, 66], [60, 50], [74, 76]]), { fill: '#ffffff' });
  },
  camera(p: Pen, c: string) {
    p.draw(poly([[34, 28], [40, 16], [60, 16], [66, 28]]), { fill: c });
    p.draw(roundRect(10, 27, 80, 52, 9), { fill: c });
    p.draw(ellipse(50, 53, 19), { fill: '#ffffff' });
    p.draw(ellipse(50, 53, 10), { fill: INK });
    p.draw(ellipse(79, 38, 3), { fill: '#ffffff' });
  },
  files(p: Pen, c: string) {
    p.draw(poly([[12, 24], [38, 24], [45, 33], [86, 33], [86, 78], [12, 78]]), { fill: c });
    p.draw(poly([[26, 20], [72, 14], [77, 50], [30, 56]]), { fill: '#ffffff' });
    p.draw(poly([[6, 44], [94, 44], [86, 79], [13, 79]]), { fill: c });
  },
  search(p: Pen, c: string) {
    p.draw(curve([[62, 60], [86, 84]]), { width: 9 });
    p.draw(ellipse(43, 41, 28), { fill: '#ffffff', width: 4 });
    p.draw(ellipse(43, 41, 20), { fill: c, stroke: null });
    p.draw(curve([[30, 38], [34, 29], [43, 26]]), { stroke: '#ffffff', width: 4 });
  },
  browse(p: Pen, c: string) {
    const boxes: [number, number, string][] = [[12, 12, c], [54, 12, '#ffffff'], [12, 52, '#ffffff'], [54, 52, c]];
    for (const [x, y, fill] of boxes) p.draw(roundRect(x, y, 34, 32, 6), { fill });
  },
  brush(p: Pen, c: string) {
    // Un bonhomme en patron, à découper et à habiller.
    p.draw(roundRect(16, 54, 34, 34, 6), { fill: c });
    p.draw(ellipse(33, 32, 17), { fill: '#ffffff' });
    p.draw(ellipse(27, 32, 2.4), { fill: INK });
    p.draw(ellipse(39, 32, 2.4), { fill: INK });
    p.draw(curve([[27, 39], [33, 43], [39, 39]]), { width: 3 });
    p.at(70, 46, 0.5, 1, 1, () => {
      p.draw(roundRect(-6, -40, 12, 48, 5), { fill: '#ffd95c' });
      p.draw(roundRect(-8, 6, 16, 11, 2), { fill: '#c9ced9' });
      p.draw(blob([[-8, 17], [8, 17], [9, 28], [0, 42], [-9, 28]]), { fill: '#ff9db5' });
    });
  },
  back(p: Pen) {
    p.draw(curve([[84, 50], [20, 50]]), { width: 9 });
    p.draw(curve([[44, 22], [17, 50], [44, 78]]), { width: 9 });
  },
} satisfies Record<string, (p: Pen, color: string) => void>;

export type IconName = keyof typeof icons;

export function icon(name: IconName, size: number, color = '#ffffff'): HTMLCanvasElement {
  const canvas = document.createElement('canvas');
  const k = Math.min(3, devicePixelRatio || 1);
  canvas.width = canvas.height = size * k;
  canvas.style.width = canvas.style.height = `${size}px`;
  canvas.setAttribute('aria-hidden', 'true');
  canvas.className = 'icon';
  const ctx = canvas.getContext('2d')!;
  ctx.scale((size * k) / 100, (size * k) / 100);
  icons[name](new Pen(ctx, { wobble: 0.9 }), color);
  return canvas;
}

