// L'accueil de l'atelier, dans la fenêtre de l'application.
import { bring, closeWindow } from '../app';
import { saveOutfits } from '../closet';
import { findCharacter } from '../data/characters';
import { NATURES, type Nature } from '../engine/engine';
import type { Companion } from '../exe/build';
import { t } from '../i18n';
import { type Look, readParts } from '../look';
import { keepOutfit, outfitOf } from '../outfits';
import { type Page, type PageMaker, go, link } from '../router';
import { edit, state } from '../state';
import { Stage, Thumb, onBar } from '../ui/actor';
import { h } from '../ui/dom';
import { icon } from '../ui/icons';
import { button, choice, heading, petChoice } from './parts';

const isNature = (text: string): text is Nature => (NATURES as readonly string[]).includes(text);

/** Ma photo, un personnage, ou l'atelier. */
export const threeWays = (): HTMLElement =>
  h('div', { class: 'choices three home-choices' },
    choice({ big: true, href: link('photo'), color: '#ffd95c', picture: icon('photo', 104, '#9bcdff'), title: t.myPhoto, text: t.myPhotoText }),
    petChoice({ big: true, href: link('personnages'), color: '#ff9db5', look: findCharacter('animals-moustache')!.look, title: t.aCharacter, text: t.aCharacterText }),
    choice({ big: true, href: link('atelier'), color: '#8fe0d6', picture: icon('brush', 104, '#8fe0d6'), title: t.workshop, text: t.workshopText }));

export const appHome: PageMaker = () => {
  const { mine } = state;
  Object.assign(state, { editing: false, name: '', nature: '' });
  if (!mine) return { el: h('div', { class: 'home' }, h('div', { class: 'home-text' }, heading(t.appFirst), h('p', {}, t.appFirstText)), threeWays(), h('p', { class: 'small' }, t.footer)) };
  const stage = new Stage({ look: mine.look, zoom: 1.5, label: t.tryHim, ...(isNature(mine.nature) && { nature: mine.nature }) });
  return {
    color: '#8fe0d6',
    el: h('div', { class: 'home' },
      h('div', { class: 'mine' }, onBar(stage),
        h('div', {}, heading(mine.name), h('p', { class: 'lead' }, t.appMineText), h('div', { class: 'actions' }, button(t.appChange, () => go(edit(mine)), 'main')))),
      h('h2', { class: 'mine-other' }, t.appAnother), threeWays(), h('p', { class: 'small' }, t.footer)),
  };
};

const onePicture = (...looks: Look[]): HTMLElement => h('span', { class: 'together' }, ...looks.map((look) => new Thumb(look).canvas));

/** Garde la tenue qu'il quitte et celle qu'il met, puis l'assoit sur la barre des tâches. */
export async function settle(companion: Companion, id?: string): Promise<void> {
  const before = id ? state.mine : null;
  await bring(companion, id);
  const worn = before ? keepOutfit(state.outfits, outfitOf(readParts(before.look.text))) : state.outfits;
  saveOutfits(keepOutfit(worn, outfitOf(readParts(companion.look.text))));
}

/** Il est fini : il arrive tout de suite. S'il y en a déjà un, on demande s'il le remplace ou s'il vient en plus. */
export function arrival(who: string, companion: Companion): Page {
  const { mine, editing } = state;
  const { look, name } = companion;
  const host = h('div', { class: 'making' });
  const back = `nom/${who}/${encodeURIComponent(name)}/${companion.nature}`;
  let left = false;
  const come = async (id?: string) => {
    host.replaceChildren(heading(t.making), onBar(new Stage({ look, reveal: true, zoom: 1.75, label: name })));
    try {
      // On lui laisse le temps de se dessiner sous les yeux.
      await Promise.all([settle(companion, id), new Promise((resolve) => setTimeout(resolve, editing ? 0 : 1600))]);
      if (left) return;
      state.editing = true; // d'ici, « Retour » le change encore
      host.replaceChildren(heading(t.appHere(name)), h('p', { class: 'lead' }, t.appHereText), onBar(new Stage({ look, zoom: 1.75, label: t.tryHim })),
        h('div', { class: 'actions' }, button(t.appMore, () => go('')), button(t.appClose, closeWindow, 'main')));
    } catch (error) {
      console.error(error);
      if (!left) host.replaceChildren(heading(t.making), h('p', { class: 'note', role: 'alert' }, t.appFailed), h('div', { class: 'actions' }, button(t.tryAgain, () => void come(id), 'main')));
    }
    if (!left) host.querySelector('h1')?.focus();
  };
  if (!mine || editing) void come(mine?.id);
  else
    host.replaceChildren(heading(t.appTwo(name, mine.name)),
      h('div', { class: 'choices two' },
        choice({ big: true, onclick: () => void come(mine.id), color: '#ffd95c', picture: onePicture(look), title: t.appReplace(mine.name), text: t.appReplaceText }),
        choice({ big: true, onclick: () => void come(), color: '#9bcdff', picture: onePicture(mine.look, look), title: t.appBeside(mine.name), text: t.appBesideText })));
  return { back, el: host, leave: () => void (left = true) };
}
