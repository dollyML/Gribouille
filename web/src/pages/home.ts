import { findCharacter } from '../data/characters';
import { t } from '../i18n';
import { isWindows } from '../platform';
import { type PageMaker, link } from '../router';
import { Actor } from '../ui/actor';
import { h } from '../ui/dom';
import { icon } from '../ui/icons';
import { arrow, sketch } from '../ui/sketch';
import { choice, petChoice } from './parts';

const CAST = ['cinema-colibri', 'animals-reglisse', 'anime-kiro', 'music-papi-metal', 'cinema-boubou', 'foot-legends', 'animals-bambou', 'cinema-barbe-miel'];
const TURN_MS = 13_000;

/** Un bout de bureau Windows dessiné, avec un compagnon qui change régulièrement. */
function desk(): { el: HTMLElement; leave: () => void } {
  const looks = CAST.flatMap((id) => findCharacter(id)?.look ?? []);
  let turn = 0;
  const actor = new Actor({ look: looks[0]!, reveal: true });
  actor.canvas.classList.add('desk-pet');
  const timer = setInterval(() => {
    if (!document.hidden) actor.play('bye');
  }, TURN_MS);
  actor.onGone = () => {
    turn = (turn + 1) % looks.length;
    actor.setLook(looks[turn]!);
    actor.play('hello');
  };

  const clock = h('span', { class: 'clock' });
  const tick = () => {
    clock.textContent = new Date().toLocaleTimeString(document.documentElement.lang, { hour: '2-digit', minute: '2-digit' });
  };
  tick();
  const clockTimer = setInterval(tick, 5000);

  const el = h(
    'div',
    { class: 'desk' },
    h('button', { class: 'desk-touch', type: 'button', 'aria-label': t.demoLabel, onclick: () => actor.click(), onpointermove: (e: PointerEvent) => actor.caress(e) }),
    h('p', { class: 'desk-hint', 'aria-hidden': 'true' }, t.demoHint, arrow()),
    actor.canvas,
    sketch(
      h('div', { class: 'taskbar', 'aria-hidden': 'true' },
        h('span', { class: 'start' }, h('i'), h('i'), h('i'), h('i')),
        h('span', { class: 'app app-1' }), h('span', { class: 'app app-2' }), h('span', { class: 'app app-3' }),
        clock,
      ),
      { radius: 10 },
    ),
  );
  return {
    el,
    leave: () => {
      clearInterval(timer);
      clearInterval(clockTimer);
    },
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
        { class: 'choices two' },
        choice({ big: true, href: link('photo'), color: '#ffd95c', picture: icon('photo', 104, '#9bcdff'), title: t.myPhoto, text: t.myPhotoText }),
        petChoice({ big: true, href: link('personnages'), color: '#ff9db5', look: findCharacter('animals-moustache')!.look, title: t.aCharacter, text: t.aCharacterText }),
      ),
      h('p', { class: 'small' }, t.footer),
    ),
  };
};
