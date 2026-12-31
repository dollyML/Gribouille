import type { Character } from '../data/characters';
import type { Look } from '../draw/look';
import { tr } from '../i18n';
import { link } from '../router';
import { Actor } from '../ui/actor';
import { h } from '../ui/dom';
import { sketch } from '../ui/sketch';

export const REPOSITORY = 'https://github.com/dollyML/Gribouille';

/** Une grande carte à choisir : un dessin, un titre, une phrase. */
export function choice(props: { href?: string; onclick?: () => void; color: string; picture: Node; title: string; text?: string; big?: boolean }): HTMLElement {
  const inside = [h('span', { class: 'choice-picture' }, props.picture), h('span', { class: 'choice-title' }, h('span', {}, props.title)), props.text ? h('span', { class: 'choice-text' }, props.text) : null];
  const attributes = { class: `choice${props.big ? ' big' : ''}`, style: `--marker:${props.color}` };
  const el = props.href
    ? h('a', { ...attributes, href: props.href }, ...inside)
    : h('button', { ...attributes, type: 'button', onclick: props.onclick }, ...inside);
  return sketch(el, { marker: true });
}

/** Carte dont le compagnon salue quand on s'approche. */
export function petChoice(props: { href: string; color: string; look: Look; title: string; text?: string; big?: boolean }): HTMLElement {
  const actor = new Actor({ look: props.look, still: true });
  const card = choice({ ...props, picture: actor.canvas });
  card.classList.add('pet-choice');
  for (const [on, off] of [['pointerenter', 'pointerleave'], ['focus', 'blur']] as const) {
    card.addEventListener(on, () => actor.wake(true));
    card.addEventListener(off, () => actor.wake(false));
  }
  return card;
}

export const characterCard = (c: Character, color: string): HTMLElement =>
  petChoice({ href: link(`nom/${c.id}`), color, look: c.look, title: c.name, text: tr(c.role) });

export const heading = (text: string): HTMLElement => h('h1', { tabindex: '-1' }, text);

export function button(label: string, onclick: () => void, kind: 'main' | 'plain' = 'plain'): HTMLButtonElement {
  return sketch(h('button', { class: `button ${kind}`, type: 'button', onclick }, h('span', {}, label)), { radius: 16 });
}
