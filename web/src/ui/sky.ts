// Le fond d'écran de l'accueil, dessiné au crayon selon le temps qu'il fait.
import { type Pt, blob, curve, ellipse, toSvg } from '../draw/pen';

export type Scenery = 'plain' | 'sun' | 'night' | 'rain' | 'snow';
const NS = 'http://www.w3.org/2000/svg';

function shape(d: string, attributes: Record<string, string>): SVGPathElement {
  const el = document.createElementNS(NS, 'path');
  el.setAttribute('d', d);
  for (const [name, value] of Object.entries(attributes)) el.setAttribute(name, value);
  return el;
}
const INK = { stroke: 'var(--ink)', 'stroke-width': '2.6', 'stroke-linejoin': 'round', 'stroke-linecap': 'round', fill: 'none' };

function drawing(name: string, width: number, height: number, ...shapes: SVGElement[]): SVGSVGElement {
  const svg = document.createElementNS(NS, 'svg');
  svg.setAttribute('viewBox', `0 0 ${width} ${height}`);
  svg.setAttribute('class', name);
  svg.append(...shapes);
  return svg;
}
const sun = () =>
  drawing('sky-sun', 120, 120, ...Array.from({ length: 10 }, (_, i) => {
    const a = (i / 10) * Math.PI * 2;
    const point = (r: number): Pt => [60 + Math.cos(a) * r, 60 + Math.sin(a) * r];
    return shape(toSvg(curve([point(40), point(54)]), i, 0.8), INK);
  }), shape(toSvg(ellipse(60, 60, 30), 4, 1.2), { ...INK, fill: '#ffd23e' }));
const moon = () => drawing('sky-sun', 120, 120, shape('M74 22A40 40 0 1 0 100 78 34 34 0 0 1 74 22Z', { ...INK, fill: '#fff3c9' }));
const cloud = (at: string, fill: string, seed: number) =>
  drawing(`sky-cloud ${at}`, 150, 70, shape(toSvg(blob([[18, 58], [8, 42], [26, 30], [44, 30], [58, 12], [86, 12], [100, 28], [126, 28], [142, 44], [130, 58], [74, 62]]), seed, 1.2), { ...INK, fill }));
const stars = () => drawing('sky-stars', 900, 160, ...Array.from({ length: 26 }, (_, i) => {
  const [x, y, r] = [(i * 347) % 900, (i * 97) % 150, 2 + (i % 3)];
  return shape(`M${x - r} ${y}h${r * 2}M${x} ${y - r}v${r * 2}`, { stroke: '#fff3c9', 'stroke-width': '2', 'stroke-linecap': 'round' });
}));

export function paintSky(el: HTMLElement, name: Scenery): void {
  const clouds = (fill: string) => [cloud('one', fill, 3), cloud('two', fill, 8)];
  el.replaceChildren(...(name === 'sun' ? [sun(), cloud('two', '#ffffff', 8)] : name === 'night' ? [stars(), moon()] : name === 'rain' ? clouds('#b9c4d6') : clouds('#ffffff')));
}
