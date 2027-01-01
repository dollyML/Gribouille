// Ce qu'il sait faire, montré par lui-même, et les animaux qu'il peut adopter.
import { MOMENTS, Story } from '../data/moments';
import { Beast, SPECIES, type Species, speciesName } from '../engine/engine';
import { lang, t } from '../i18n';
import { link } from '../router';
import { density, reducedMotion, watch } from '../ui/actor';
import { h } from '../ui/dom';
import { Moment } from '../ui/moment';
import { sketch } from '../ui/sketch';
import { button } from './parts';

/** Anime un dessin au premier regard, puis chaque fois qu'on s'en approche. */
function liven(el: HTMLElement, play: (on: boolean) => void): void {
  let first = true;
  let timer = 0;
  const go = (seconds: number): void => {
    clearTimeout(timer);
    play(true);
    timer = window.setTimeout(() => play(false), seconds * 1000);
  };
  watch(el, (on) => {
    if (!on) return clearTimeout(timer), play(false);
    if (first) go(6);
    first = false;
  });
  el.addEventListener('pointerenter', () => go(30));
  el.addEventListener('pointerleave', () => go(0.6));
}

export function moments(): HTMLElement {
  return h('section', { class: 'life' }, h('h2', {}, t.lifeTitle),
    h('div', { class: 'moments' }, ...MOMENTS.map((one, i) => {
      const moment = new Moment(new Story(one));
      const seat = i === 0 ? h('span', { class: 'moment-pane' }, h('i'), h('i'), h('i')) : h('span', { class: 'moment-bar' });
      const [title, text] = t.life[i]!;
      const el = h('div', { class: 'moment' }, h('div', { class: 'moment-scene', 'aria-hidden': 'true' }, sketch(seat, { radius: 8 }), moment.canvas), h('h3', {}, title), h('p', {}, text));
      liven(el, (on) => moment.play(on));
      return el;
    })),
    h('p', { class: 'small life-private' }, t.lifePrivate, ' ', h('a', { href: link('confidentialite') }, t.lifePrivateLink)));
}

// Plus large que l'animal : ses tours débordent sur ses voisins.
const CAGE = { width: 150, height: 100, ground: 86 };

function beast(species: Species, seed: number): { el: HTMLElement; restyle: () => void } {
  const animal = new Beast(species, seed);
  const canvas = h('canvas', { class: 'beast-pet', 'aria-hidden': 'true' });
  let [running, last, until] = [0, 0, 0];
  const paint = (step: number): void => {
    const k = (canvas.clientWidth * density()) / CAGE.width;
    if (!k) return;
    const [w, hgt] = [Math.round(CAGE.width * k), Math.round(CAGE.height * k)];
    if (canvas.width !== w || canvas.height !== hgt) Object.assign(canvas, { width: w, height: hgt });
    canvas.getContext('2d')!.putImageData(animal.draw(step, w, hgt, k, w / 2, CAGE.ground * k), 0, 0);
  };
  const play = (what: 'look' | 'trick' | 'love', seconds: number): void => {
    if (reducedMotion.matches) return paint(0.5);
    animal.play(what, seconds);
    until = performance.now() + seconds * 1000 + 700;
    cancelAnimationFrame(running);
    last = performance.now();
    const step = (now: number): void => {
      if (now < until) running = requestAnimationFrame(step);
      if (now - last < 1000 / 75) return;
      paint(Math.min(0.1, (now - last) / 1000));
      last = now;
    };
    running = requestAnimationFrame(step);
  };
  const restyle = (): void => {
    animal.dress();
    play('trick', 3.2);
  };
  new ResizeObserver(() => paint(0)).observe(canvas);
  const el = h('button', { class: 'beast', type: 'button', onclick: restyle, onpointerenter: () => performance.now() > until && play('love', 1.8) }, canvas, h('span', {}, speciesName(species, lang === 'fr')));
  watch(el, (on) => on || cancelAnimationFrame(running));
  return { el, restyle };
}

export function beasts(): HTMLElement {
  const all = SPECIES.map((species, i) => beast(species, 5 + i * 37));
  return h('section', { class: 'life' }, h('h2', {}, t.beastsTitle), h('p', {}, t.beastsText),
    h('div', { class: 'beasts' }, ...all.map(({ el }) => el)),
    h('div', { class: 'actions tight' }, button(t.beastsDress, () => all.forEach(({ restyle }, i) => setTimeout(restyle, i * 70)))));
}
