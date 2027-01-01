import { inApp } from '../app';
import { findCategory, findCharacter } from '../data/characters';
import { NATURES, type Nature } from '../engine/engine';
import { type Companion, buildFile, fileName } from '../exe/build';
import { lang, t } from '../i18n';
import type { Look } from '../look';
import { isWindows } from '../platform';
import { type Page, type PageMaker, go, shareUrl } from '../router';
import { lookOf, state } from '../state';
<<<<<<< HEAD
import { STORE_URL, rememberInstalled, usesStore, wasInstalled } from '../store';
=======
>>>>>>> ancien-compagnon
import { Stage, Thumb, onBar } from '../ui/actor';
import { h } from '../ui/dom';
import { sketch } from '../ui/sketch';
import { arrival } from './app';
import { REPOSITORY, button, heading } from './parts';

const missing = (who: string): string => (who === 'photo' ? 'photo' : 'personnages');

const isNature = (text: string): text is Nature => (NATURES as readonly string[]).includes(text);

/** L'adresse porte déjà le nom et le caractère quand elle vient d'un autre appareil. */
export const namePage: PageMaker = ([who = '', shared = '', sharedNature = '']) => {
  const look = lookOf(who);
  if (!look) return missing(who);
  const character = findCharacter(who);
  const first = sharedNature || state.nature;
  let nature = isNature(first) ? first : 'surprise';
  const stage = new Stage({ look, reveal: true, zoom: 1.75, label: t.tryHim, ...(isNature(nature) && { nature }) });
  const input = h('input', { id: 'name', type: 'text', maxlength: '18', autocomplete: 'off', spellcheck: 'false', enterkeyhint: 'done', 'aria-describedby': 'name-help' });
  input.value = shared.slice(0, 18) || character?.name || state.name || (who === 'photo' ? t.namePhoto : t.nameAvatar);
  const help = h('p', { id: 'name-help', class: 'field-help', role: 'alert' });
  input.addEventListener('input', () => (help.textContent = ''));
  const submit = (e: Event) => {
    e.preventDefault();
    const name = input.value.trim();
    if (!name) {
      help.textContent = t.nameEmpty;
      input.focus();
      return;
    }
    Object.assign(state, { name, nature });
    go(`pret/${who}/${encodeURIComponent(name)}/${nature}`);
  };
  const natures = ([...NATURES, 'surprise'] as const).map((id) => {
    const radio = h('input', { type: 'radio', name: 'nature', value: id, checked: id === nature, 'aria-label': t.natures[id][0], 'aria-description': t.natures[id][1], onchange: () => {
      nature = id;
      if (isNature(id)) stage.setNature(id);
    } });
    return h('label', { class: 'nature' }, radio, sketch(h('span', { class: 'nature-card' }, h('strong', {}, t.natures[id][0]), h('span', {}, t.natures[id][1])), { radius: 14 }));
  });
<<<<<<< HEAD
  const make = sketch(h('button', { class: 'button main', type: 'submit' }, h('span', {}, t.make)), { radius: 16 });
=======
  const make = sketch(h('button', { class: 'button main', type: 'submit' }, h('span', {}, inApp ? (state.editing ? t.appDone : t.appGo) : t.make)), { radius: 16 });
>>>>>>> ancien-compagnon
  const category = character && findCategory(character.category);
  return {
    ...(category && { color: category.color }),
    back: character ? `categories/${character.category}/${character.genre}` : who === 'photo' ? 'atelier/photo' : `atelier/${who}`,
    el: h('div', { class: 'studio' },
      h('div', { class: 'studio-pet' }, onBar(stage), h('p', { class: 'small' }, t.tryHim), character && button(t.restyle, () => go(`atelier/${look.text}`))),
      h('form', { class: 'studio-form', onsubmit: submit, novalidate: true }, heading(t.nameTitle), h('label', { for: 'name' }, t.nameLabel), sketch(h('div', { class: 'field' }, input), { radius: 22 }), help,
        h('h2', {}, t.natureTitle), h('div', { class: 'natures', role: 'radiogroup', 'aria-label': t.natureTitle }, ...natures),
        h('div', { class: 'actions' }, make))),
  };
};

let baseExe: Promise<Uint8Array> | undefined;
function loadBase(): Promise<Uint8Array> {
  baseExe ??= fetch(`${import.meta.env.BASE_URL}gribouille-base.bin`).then(async (response) => {
    const bytes = new Uint8Array(await response.arrayBuffer());
    // Certains hébergeurs renvoient une page d'erreur avec le code 200.
    if (!response.ok || bytes[0] !== 0x4d || bytes[1] !== 0x5a) throw new Error(`programme de base : ${response.status}`);
    return bytes;
  });
  baseExe.catch(() => (baseExe = undefined));
  return baseExe;
}

export const readyPage: PageMaker = ([who = '', name = '', nature = '']) => {
  const look = lookOf(who);
  if (!look) return missing(who);
  if (!name.trim()) return `nom/${who}`;
  const companion: Companion = { look, name: name.slice(0, 18), nature: isNature(nature) ? nature : 'surprise', lang };
<<<<<<< HEAD
=======
  if (inApp) return arrival(who, companion);
>>>>>>> ancien-compagnon
  return isWindows() ? windowsPage(who, companion) : sharePage(who, companion);
};

function windowsPage(who: string, companion: Companion): Page {
  const { look, name } = companion;
<<<<<<< HEAD
  const store = usesStore();
=======
>>>>>>> ancien-compagnon
  const host = h('div', {});
  let left = false;
  let url = '';
  const make = async () => {
    host.replaceChildren(h('div', { class: 'making' }, heading(t.making), onBar(new Stage({ look, reveal: true, zoom: 1.75, label: name }))));
    try {
      // Tout est fait en un instant ; on lui laisse quand même le temps de se dessiner sous les yeux.
<<<<<<< HEAD
      const [bytes] = await Promise.all([(store ? Promise.resolve(null) : loadBase()).then((base) => buildFile(base, companion)), new Promise((resolve) => setTimeout(resolve, 1900))]);
=======
      const [bytes] = await Promise.all([loadBase().then((base) => buildFile(base, companion)), new Promise((resolve) => setTimeout(resolve, 1900))]);
>>>>>>> ancien-compagnon
      if (left) return;
      url = URL.createObjectURL(new Blob([bytes], { type: 'application/vnd.microsoft.portable-executable' }));
    } catch (error) {
      console.error(error);
      if (!left) host.replaceChildren(heading(t.making), h('p', { class: 'note', role: 'alert' }, t.makeFailed), h('div', { class: 'actions' }, button(t.tryAgain, () => void make(), 'main')));
      return;
    }
    const file = fileName(name, '.exe');
    const download = h('a', { class: 'download-link', href: url, download: file }, t.downloadAgain);
    host.replaceChildren(guide(look, name, file, download));
    host.querySelector('h1')?.focus();
    download.click();
  };
  void make();
  return {
    back: `nom/${who}/${encodeURIComponent(name)}/${companion.nature}`,
    el: host,
    leave: () => {
      left = true;
      if (url) setTimeout(() => URL.revokeObjectURL(url), 60_000); // le téléchargement peut être encore en cours
    },
  };
}

const downloadPicture = (look: Look, file: string): HTMLElement =>
  h('div', { class: 'shot-browser' }, h('div', { class: 'shot-bar' }, h('i'), h('i'), h('b', {}, '↓')),
    sketch(h('div', { class: 'shot-file' }, new Thumb(look, 'head').canvas, h('span', {}, file)), { radius: 12 }));
<<<<<<< HEAD

const storePicture = (): HTMLElement =>
  h('div', { class: 'shot-browser' }, h('div', { class: 'shot-bar' }, h('i'), h('i')),
    h('div', { class: 'shot-store' }, h('img', { src: `${import.meta.env.BASE_URL}favicon.svg`, alt: '' }), h('strong', {}, 'Gribouille'), h('span', { class: 'shot-get' }, t.storeGet)));
=======
>>>>>>> ancien-compagnon

const answer = (title: string, ...text: (string | Node)[]): HTMLElement => h('details', {}, h('summary', {}, title), h('p', {}, ...text));
const codeLink = (): HTMLElement => h('a', { href: REPOSITORY, target: '_blank', rel: 'noopener' }, t.code);

<<<<<<< HEAD
/** Les deux étapes avec l'application du Microsoft Store : l'installer une fois, puis ouvrir le fichier. */
function storeGuide(look: Look, name: string, file: string, url: string): HTMLElement {
  const install = sketch(h('a', { class: 'button', href: STORE_URL, target: '_blank', rel: 'noopener' }, h('span', {}, t.install)), { radius: 16 });
  const receive = sketch(h('a', { class: 'button', href: url, download: file }, h('span', {}, t.receive(name))), { radius: 16 });
  const done = h('p', { class: 'done', role: 'status' });
  const received = h('p', { class: 'done', role: 'status' });
  // Un seul bouton en couleur à la fois : celui sur lequel il faut cliquer maintenant.
  const show = (installed: boolean) => {
    install.classList.toggle('main', !installed);
    receive.classList.toggle('main', installed);
    done.textContent = installed ? t.installed : '';
  };
  show(wasInstalled());
  install.addEventListener('click', () => {
    rememberInstalled();
    show(true);
  });
  receive.addEventListener('click', () => (received.textContent = t.received(file)));
  return h('div', { class: 'guide' },
    h('div', { class: 'guide-top' }, new Thumb(look, 'happy').canvas, h('div', {}, heading(t.ready(name)), h('p', { class: 'lead' }, t.twoSteps))),
    h('ol', { class: 'two-steps' },
      h('li', {}, h('h2', {}, t.installTitle), h('p', {}, t.installText), h('div', { class: 'step-action' }, install, done),
        sketch(h('div', { class: 'shot', 'aria-hidden': 'true' }, storePicture()))),
      h('li', {}, h('h2', {}, t.receiveTitle(name)), h('p', {}, t.receiveText), h('div', { class: 'step-action' }, receive, received),
        sketch(h('div', { class: 'shot', 'aria-hidden': 'true' }, downloadPicture(look, file))))),
    h('div', { class: 'answers' },
      answer(t.playTitle, t.playText),
      answer(t.noticeTitle, t.noticeText),
      answer(t.weatherTitle, t.weatherText),
      answer(t.goodbyeTitle, t.goodbyeAppText),
      answer(t.whichAppTitle, t.whichAppText),
      answer(t.safeTitle, t.safeText, ' ', codeLink())),
    h('div', { class: 'actions' }, button(t.another, () => go(''))),
  );
}

=======
>>>>>>> ancien-compagnon
function guide(look: Look, name: string, file: string, download: HTMLElement): HTMLElement {
  const step = (title: string, text: string, picture: HTMLElement) => h('li', {}, sketch(h('div', { class: 'shot', 'aria-hidden': 'true' }, picture)), h('h2', {}, title), h('p', {}, text));
  const circled = (text: string) => sketch(h('span', { class: 'circled' }, text), { radius: 40 });
  return h('div', { class: 'guide' },
    h('div', { class: 'guide-top' }, new Thumb(look, 'happy').canvas, h('div', {}, heading(t.ready(name)), h('p', { class: 'lead' }, t.readyText(file)), download)),
    h('ol', {},
      step(t.step1, t.step1Text(file), downloadPicture(look, file)),
      step(t.step2, t.step2Text, h('div', { class: 'shot-blue' }, h('strong', {}, t.winTitle), circled(t.winMore), h('span', { class: 'shot-button' }, t.winDont))),
      step(t.step3, t.step3Text, h('div', { class: 'shot-blue' }, h('strong', {}, t.winTitle), h('span', { class: 'shot-row' }, circled(t.winRun), h('span', { class: 'shot-button' }, t.winDont)))),
    ),
    h('div', { class: 'answers' },
      answer(t.playTitle, t.playText),
      answer(t.noticeTitle, t.noticeText),
      answer(t.weatherTitle, t.weatherText),
      answer(t.goodbyeTitle, t.goodbyeText),
      answer(t.blockedTitle, t.blockedText),
      answer(t.safeTitle, t.safeText, ' ', codeLink())),
    h('div', { class: 'actions' }, button(t.another, () => go(''), 'main')),
  );
}

function sharePage(who: string, { look, name, nature }: Companion): Page {
  const url = who === 'photo' ? shareUrl('photo') : shareUrl(`nom/${who}/${encodeURIComponent(name)}/${nature}`);
  const field = h('input', { class: 'share-url', readonly: true, value: url, 'aria-label': t.copy, onfocus: () => field.select() });
  const status = h('p', { class: 'field-help ok', role: 'status' });
  const copy = async () => {
    try {
      await navigator.clipboard.writeText(url);
      status.textContent = t.copied;
    } catch {
      field.focus(); // le lien est sélectionné, prêt à être copié à la main
    }
  };
  return {
    back: `nom/${who}/${encodeURIComponent(name)}/${nature}`,
    el: h('div', { class: 'making' }, onBar(new Stage({ look, zoom: 1.6, label: t.tryHim, ...(nature !== 'surprise' && { nature }) })), heading(t.phoneTitle(name)), h('p', { class: 'lead' }, who === 'photo' ? t.phonePhotoText : t.phoneText),
      sketch(h('div', { class: 'field' }, field), { radius: 22 }),
      h('div', { class: 'actions' },
        'share' in navigator ? button(t.share, () => void navigator.share({ title: 'Gribouille', url }).catch(() => {}), 'main') : null,
        button(t.copy, () => void copy(), 'share' in navigator ? 'plain' : 'main')),
      status),
  };
}
