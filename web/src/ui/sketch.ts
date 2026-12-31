// Bordures dessinées à la main, et coloriage au feutre quand on passe sur une carte.
import { type Pt, curve, poly, roundRect, toSvg } from '../draw/pen';

const NS = 'http://www.w3.org/2000/svg';
let nextSeed = 1;

function path(d: string, name: string): SVGPathElement {
  const el = document.createElementNS(NS, 'path');
  el.setAttribute('d', d);
  el.setAttribute('class', name);
  return el;
}

/** Aller-retour de feutre qui couvre toute la carte. */
function scribble(w: number, h: number, seed: number): string {
  const step = 17;
  const points: Pt[] = [];
  const slant = Math.min(60, h * 0.5);
  for (let x = -slant, up = true; x < w + slant + step; x += step, up = !up) points.push(up ? [x, h + 8] : [x + slant, -8]);
  return toSvg({ points: poly(points, false).points, closed: false }, seed, 1.5);
}

interface Options {
  radius?: number;
  /** Colorie la carte au survol. */
  marker?: boolean;
}

export function sketch<T extends HTMLElement>(el: T, { radius = 18, marker = false }: Options = {}): T {
  const svg = document.createElementNS(NS, 'svg');
  svg.setAttribute('class', 'sketch-lines');
  svg.setAttribute('aria-hidden', 'true');
  el.classList.add('sketch');
  el.prepend(svg);
  const seed = nextSeed++ * 17;
  let [lastW, lastH] = [0, 0];
  const draw = () => {
    const w = el.offsetWidth;
    const h = el.offsetHeight;
    if (!w || !h || (w === lastW && h === lastH)) return;
    [lastW, lastH] = [w, h];
    svg.setAttribute('viewBox', `0 0 ${w} ${h}`);
    const outline = roundRect(2.5, 2.5, w - 5, h - 5, Math.min(radius, h / 2 - 3));
    const lines = [0, 1, 2].map((i) => path(toSvg(outline, seed + i * 7, 1.3), `line line-${i}`));
    const fill = path(toSvg(outline, seed, 1.3), 'fill');
    svg.replaceChildren(fill);
    if (marker) {
      const id = `clip-${seed}`;
      const clip = document.createElementNS(NS, 'clipPath');
      clip.id = id;
      clip.append(path(toSvg(outline, seed, 1.3), ''));
      const stroke = path(scribble(w, h, seed), 'marker');
      stroke.setAttribute('pathLength', '1');
      stroke.setAttribute('clip-path', `url(#${id})`);
      svg.append(clip, stroke);
    }
    svg.append(...lines);
  };
  new ResizeObserver(draw).observe(el);
  return el;
}

/** Petite flèche courbe à la main. */
export function arrow(): SVGSVGElement {
  const svg = document.createElementNS(NS, 'svg');
  svg.setAttribute('viewBox', '0 0 60 44');
  svg.setAttribute('class', 'arrow');
  svg.setAttribute('aria-hidden', 'true');
  svg.append(
    path(toSvg(curve([[4, 8], [22, 6], [42, 14], [52, 34]]), 3, 0.7), ''),
    path(toSvg(curve([[40, 28], [53, 36], [57, 21]]), 9, 0.7), ''),
  );
  return svg;
}
