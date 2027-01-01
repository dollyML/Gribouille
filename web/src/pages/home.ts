import { findCharacter } from '../data/characters';
import type { World } from '../engine/engine';
import { lang, t } from '../i18n';
import { isWindows } from '../platform';
import { type PageMaker, link } from '../router';
import { Stage } from '../ui/actor';
import { h } from '../ui/dom';
import { icon } from '../ui/icons';
import { arrow, sketch } from '../ui/sketch';
import { type Scenery, paintSky } from '../ui/sky';
import { choice, petChoice } from './parts';

const CAST = ['anime-kiro', 'life-tuque', 'animals-ruse', 'music-kaya-flow', 'cinema-clochette', 'animals-braise', 'games-combo', 'cinema-barbe-miel', 'music-maalem-idir', 'animals-bambou'];

interface Mood {
  label: string;
  sky: Scenery;
  world: Partial<World>;
}
const GAMES = ['music', 'ball', 'dance', 'juggle', 'flip'] as const;
const at = (month: number, hour: number, minute = 0): Date => new Date(new Date().getFullYear(), month - 1, 12, hour, minute);

/** Un bout de bureau Windows dessiné, avec un compagnon qui y vit pour de vrai. */
function desk(): { el: HTMLElement; leave: () => void } {
  const looks = CAST.flatMap((id) => findCharacter(id)?.look ?? []);
  let turn = Math.floor(Math.random() * 3);
  const small = innerWidth < 640;
  const stage = new Stage({ look: looks[turn]!, reveal: true, zoom: small ? 1.15 : 1.5, home: small ? 0.5 : 0.62, label: t.demoLabel });
  stage.world.seasonal = true;

  const clock = h('span', { class: 'clock' });
  const battery = h('span', { class: 'battery', hidden: true }, h('i'), h('b', {}, '8 %'));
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
  const low = chip(t.demoBattery, () => {
    const on = !pressed(low);
    press(low, on);
    battery.hidden = !on;
    // Débrancher, puis rebrancher : il s'inquiète, puis il souffle.
    Object.assign(stage.world, on ? { battery: 8, charging: false } : { battery: 8, charging: true });
  }, true);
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
      h('span', { class: 'tray' }, battery, clock)), { radius: 10 }),
    stage.el);
  el.addEventListener('pointerdown', () => (hint.hidden ||= !away.disabled));
  scenery('plain');
  tick();
  const timer = setInterval(tick, 5000);
  return {
    el: h('div', {}, el,
      h('div', { class: 'chips', role: 'group', 'aria-label': t.demoTry },
        weather,
        chip(t.demoCookie, () => stage.feed('cookie')),
        play,
        chip(t.demoHug, () => stage.ask('hug')),
        away, low, another)),
    leave: () => clearInterval(timer),
  };
}

export const home: PageMaker = () => {
  const { el: scene, leave } = desk();
  return {
    leave,
    el: h(
      'div',
      { class: 'home' },
      scene,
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
    ),
  };
};
