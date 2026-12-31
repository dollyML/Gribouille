import '@fontsource-variable/shantell-sans/full.css';
import './style.css';
import { lang, setLang, t } from './i18n';
import { categories, chooseHow, genre, genres, searchPage } from './pages/characters';
import { home } from './pages/home';
import { namePage, readyPage } from './pages/make';
import { cameraPage, choosePhoto, clothesPage, framePage } from './pages/photo';
import { REPOSITORY } from './pages/parts';
import { privacyPage } from './pages/privacy';
import { type Page, type PageMaker, currentPath, link } from './router';
import { h } from './ui/dom';
import { icon } from './ui/icons';
import { sketch } from './ui/sketch';

const ROUTES: Record<string, PageMaker> = {
  '': home,
  photo: choosePhoto,
  camera: cameraPage,
  cadrer: framePage,
  habits: clothesPage,
  personnages: chooseHow,
  chercher: searchPage,
  categories: (args) => (args[1] ? genre(args) : args[0] ? genres(args) : categories(args)),
  nom: namePage,
  pret: readyPage,
  confidentialite: privacyPage,
};

const app = document.querySelector<HTMLElement>('#app')!;
let page: Page | null = null;

function render(moveFocus: boolean): void {
  const [name = '', ...args] = currentPath();
  const next = (ROUTES[name] ?? (() => ''))(args);
  if (typeof next === 'string') {
    history.replaceState(null, '', next ? link(next) : '#/');
    render(moveFocus);
    return;
  }
  page?.leave?.();
  page = next;
  document.documentElement.lang = lang;
  document.title = t.title;
  document.querySelector('meta[name=description]')?.setAttribute('content', t.description);

  const isHome = name === '';
  const header = h('header', {},
    isHome
      ? h('span', { class: 'logo' }, 'Gribouille')
      : h('a', { class: 'logo', href: '#/', 'aria-label': `Gribouille, ${t.home}` }, 'Gribouille'),
    h('button', { class: 'lang', type: 'button', lang: lang === 'fr' ? 'en' : 'fr', onclick: () => { setLang(lang === 'fr' ? 'en' : 'fr'); render(false); } }, t.otherLang));
  const { back } = next;
  const main = h('main', { class: isHome ? '' : 'inner', style: next.color ? `--page:${next.color}` : '' },
    back !== undefined && sketch(h('a', { class: 'back', href: back ? link(back) : '#/' }, icon('back', 24), h('span', {}, t.back)), { radius: 14 }),
    next.el);
  const footer = h('footer', {}, h('span', {}, t.madeBy), h('a', { href: link('confidentialite') }, t.privacyLink), h('a', { href: REPOSITORY, target: '_blank', rel: 'noopener' }, t.code));
  app.replaceChildren(header, main, footer);
  if (moveFocus) {
    scrollTo(0, 0);
    main.querySelector<HTMLElement>('h1')?.focus({ preventScroll: true });
  }
}

addEventListener('hashchange', () => render(true));
void document.fonts.load('750 20px "Shantell Sans Variable"').finally(() => render(false));
