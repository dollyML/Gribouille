import { findCharacter } from '../data/characters';
import { SPECIES, type World } from '../engine/engine';
import { lang, t } from '../i18n';
import { isWindows } from '../platform';
<<<<<<< HEAD
import { type PageMaker, link } from '../router';
import { Stage } from '../ui/actor';
import { h } from '../ui/dom';
import { icon } from '../ui/icons';
=======
import type { PageMaker } from '../router';
import { STORE_URL, isShowcase } from '../store';
import { Stage } from '../ui/actor';
import { h } from '../ui/dom';
>>>>>>> ancien-compagnon
import { Pane } from '../ui/pane';
import { arrow, sketch } from '../ui/sketch';
import { type Scenery, paintSky } from '../ui/sky';
import { Tune } from '../ui/tune';
import { beasts, moments } from './life';
<<<<<<< HEAD
import { choice, petChoice } from './parts';
=======
import { threeWays } from './app';
>>>>>>> ancien-compagnon

const CAST = ['anime-kiro', 'life-tuque', 'animals-ruse', 'music-kaya-flow', 'cinema-clochette', 'animals-braise', 'games-combo', 'cinema-barbe-miel', 'music-maalem-idir', 'animals-bambou'];

interface Mood {
  label: string;
  sky: Scenery;
  world: Partial<World>;
}
const GAMES = ['ball', 'magic', 'flip', 'bubbles', 'music', 'moonwalk', 'juggle', 'float', 'spin'] as const;
const at = (month: number, hour: number, minute = 0): Date => new Date(new Date().getFullYear(), month - 1, 12, hour, minute);

/** Un bout de bureau Windows dessiné, avec un compagnon qui y vit pour de vrai. */
function desk(): { el: HTMLElement; leave: () => void } {
  const looks = CAST.flatMap((id) => findCharacter(id)?.look ?? []);
  let turn = Math.floor(Math.random() * 3);
  const small = innerWidth < 640;
  const stage = new Stage({ look: looks[turn]!, reveal: true, zoom: small ? 1.15 : 1.5, home: small ? 0.6 : 0.62, pane: new Pane(t.demoPane, small ? 0.04 : 0.13), label: t.demoLabel });
  stage.world.seasonal = true;

  const clock = h('span', { class: 'clock' });
  const sky = h('div', { class: 'sky', 'aria-hidden': 'true' });
  const tick = () => {
    clock.textContent = (stage.world.date ?? new Date()).toLocaleTimeString(lang, { hour: '2-digit', minute: '2-digit' });
  };

  const moods: Mood[] = [
    { label: t.demoSummer, sky: 'sun', world: { date: at(7, 14), sky: 'clear', celsius: 30 } },
    { label: t.demoNight, sky: 'night', world: { date: at(1, 23, 10), sky: 'clear', celsius: -18 } },
    { label: t.demoRain, sky: 'rain', world: { date: at(4, 15), sky: 'rain', celsius: 9 } },
    { label: t.demoSnow, sky: 'snow', world: { date: at(1, 11), sky: 'snow', celsius: -6 } },
  ];
  const chip = (label: string, onclick: () => void, toggle = false) =>
    sketch(h('button', { class: 'chip', type: 'button', onclick, ...(toggle && { 'aria-pressed': 'false' }) }, label), { radius: 14 });
  const press = (el: HTMLElement, on: boolean) => el.setAttribute('aria-pressed', String(on));
  const pressed = (el: HTMLElement) => el.getAttribute('aria-pressed') === 'true';

  // Un seul bouton pour le ciel : chaque clic montre le temps suivant, puis on revient au vrai.
  let sight = -1;
  const weather = chip(t.demoWeather, () => {
    sight = sight + 1 < moods.length ? sight + 1 : -1;
    const mood = moods[sight];
    for (const key of ['date', 'sky', 'celsius'] as const) delete stage.world[key];
    if (mood) Object.assign(stage.world, mood.world);
    scenery(mood?.sky ?? 'plain');
    weather.title = mood?.label ?? '';
    tick();
  });
  let game = 0;
  const play = chip(t.demoPlay, () => stage.ask(GAMES[game++ % GAMES.length]!));
  const scenery = (name: Scenery) => {
    el.dataset.sky = name;
    paintSky(sky, name);
  };
  // Les temps de la musique arrivent jusqu'à lui par son petit monde, comme ceux de l'ordinateur dans l'application.
  const tune = new Tune();
  Object.defineProperty(stage.world, 'music', { get: () => tune.now, enumerable: true });
  const music = chip(t.demoMusic, () => {
    const on = !pressed(music);
    press(music, on);
    if (on) tune.play();
    else tune.stop();
  }, true);
  let species = Math.floor(Math.random() * SPECIES.length);
  const pet = chip(t.demoPet, () => stage.adopt(SPECIES[species++ % SPECIES.length]!));
  const away = chip(t.demoAway, () => {
    away.disabled = true;
    hint.replaceChildren(t.demoAwayHint);
    hint.hidden = false;
    stage.leaveAlone(5, () => {
      away.disabled = false;
      hint.hidden = true;
    });
  });
  const another = chip(t.demoAnother, () => {
    turn = (turn + 1) % looks.length;
    stage.setLook(looks[turn]!);
    stage.ask('hello');
  });
  const hint = h('p', { class: 'desk-hint' }, t.demoHint, arrow());
  const el = h('div', { class: 'desk' }, sky, hint,
    sketch(h('div', { class: 'taskbar', 'aria-hidden': 'true' },
      h('span', { class: 'start' }, h('i'), h('i'), h('i'), h('i')),
      h('span', { class: 'app app-1' }), h('span', { class: 'app app-2' }), h('span', { class: 'app app-3' }),
      h('span', { class: 'tray' }, clock)), { radius: 10 }),
    stage.el);
  scenery('plain');
  tick();
  const timer = setInterval(tick, 5000);
  const scene = h('div', {}, el,
    h('div', { class: 'chips', role: 'group', 'aria-label': t.demoTry },
      music,
      chip(t.demoClimb, () => stage.ask('climb')),
      pet, play,
      chip(t.demoCookie, () => stage.feed('cookie')),
      chip(t.demoHug, () => stage.ask('hug')),
      weather, away, another));
  // Dès qu'on a touché à quelque chose, on a compris : le petit mot s'efface.
  scene.addEventListener('pointerdown', () => (hint.hidden ||= !away.disabled));
  return { el: scene, leave: () => (clearInterval(timer), tune.stop()) };
}

/** Le seul bouton de la vitrine. */
const getIt = (): HTMLElement =>
  h('div', { class: 'get' }, sketch(h('a', { class: 'button main', href: STORE_URL, target: '_blank', rel: 'noopener' }, h('span', {}, t.getIt)), { radius: 18 }),
    h('p', { class: 'small' }, isWindows() ? t.getItText : t.getItElsewhere));

export const home: PageMaker = () => {
  const { el: scene, leave } = desk();
  return {
    leave,
    el: h(
      'div',
      { class: 'home' },
      scene,
<<<<<<< HEAD
      h('div', { class: 'home-text' }, h('h1', { tabindex: '-1' }, t.headline), h('p', {}, t.intro)),
      !isWindows() && h('p', { class: 'note' }, t.notWindows),
      h(
        'div',
        { class: 'choices three home-choices' },
        choice({ big: true, href: link('photo'), color: '#ffd95c', picture: icon('photo', 104, '#9bcdff'), title: t.myPhoto, text: t.myPhotoText }),
        petChoice({ big: true, href: link('personnages'), color: '#ff9db5', look: findCharacter('animals-moustache')!.look, title: t.aCharacter, text: t.aCharacterText }),
        choice({ big: true, href: link('atelier'), color: '#8fe0d6', picture: icon('brush', 104, '#8fe0d6'), title: t.workshop, text: t.workshopText }),
      ),
      h('p', { class: 'small' }, t.footer),
      moments(),
      beasts(),
=======
      h('div', { class: 'home-text' }, h('h1', { tabindex: '-1' }, t.headline), h('p', {}, isShowcase() ? t.introStore : t.intro)),
      ...(isShowcase() ? [getIt()] : [!isWindows() && h('p', { class: 'note' }, t.notWindows), threeWays(), h('p', { class: 'small' }, t.footer)]),
      moments(),
      beasts(),
      isShowcase() && getIt(),
>>>>>>> ancien-compagnon
    ),
  };
};
