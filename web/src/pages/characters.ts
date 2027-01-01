import { CATEGORIES, CHARACTERS, type Category, findCategory, findCharacter, inGenre } from '../data/characters';
import { search } from '../data/search';
import { t, tr } from '../i18n';
import { type PageMaker, link } from '../router';
import { h } from '../ui/dom';
import { icon } from '../ui/icons';
import { sketch } from '../ui/sketch';
import { characterCard, choice, heading, petChoice } from './parts';

export const chooseHow: PageMaker = () => ({
  back: '',
  el: h('div', {}, heading(t.findCharacter), h('div', { class: 'choices two' },
    choice({ big: true, href: link('chercher'), color: '#9bcdff', picture: icon('search', 104, '#cfe7ff'), title: t.searchByName, text: t.searchByNameText }),
    choice({ big: true, href: link('categories'), color: '#8fdca6', picture: icon('browse', 104, '#ffd95c'), title: t.browse, text: t.browseText }),
  )),
});

const IDEAS = ['anime-kiro', 'animals-braise', 'foot-reine-zephyr', 'cinema-barbe-miel', 'life-erabelle', 'animals-chapardeur', 'cinema-sire-gontran', 'games-combo'];
const colorOf = (category: string) => findCategory(category)!.color;
let lastQuery = '';

export const searchPage: PageMaker = () => {
  const input = h('input', { type: 'search', id: 'search', autocomplete: 'off', spellcheck: 'false', enterkeyhint: 'search', maxlength: '40', placeholder: t.searchPlaceholder, 'aria-label': t.searchTitle });
  const count = h('p', { class: 'count', 'aria-live': 'polite' });
  const grid = h('div', { class: 'choices grid' });
  const show = () => {
    lastQuery = input.value;
    const query = input.value.trim();
    const found = query ? search(query) : IDEAS.flatMap((id) => findCharacter(id) ?? []);
    count.textContent = query ? (found.length ? t.results(found.length) : t.noResult(query)) : t.searchIdeas;
    count.classList.toggle('empty', Boolean(query) && !found.length);
    grid.replaceChildren(...found.slice(0, 40).map((c) => characterCard(c, colorOf(c.category))));
  };
  input.value = lastQuery;
  input.addEventListener('input', show);
  show();
  const form = sketch(h('form', { class: 'field', role: 'search', onsubmit: (e: Event) => { e.preventDefault(); input.blur(); } }, icon('search', 38, '#cfe7ff'), input), { radius: 22 });
  return { back: 'personnages', el: h('div', {}, heading(t.searchTitle), form, count, grid) };
};

/** Le personnage qui représente une catégorie sur sa carte. */
const FACES: Record<Category['id'], string> = {
  anime: 'anime-lumi', foot: 'foot-chava', cinema: 'cinema-rosalie-lasso', music: 'music-riff', games: 'games-lag', animals: 'animals-braise', life: 'life-tuque', party: 'party-confetti',
};

export const categories: PageMaker = () => ({
  back: 'personnages',
  el: h('div', {}, heading(t.chooseCategory), h('div', { class: 'choices three' },
    ...CATEGORIES.map((c) => petChoice({ href: link(`categories/${c.id}`), color: c.color, look: (findCharacter(FACES[c.id]) ?? CHARACTERS[0]!).look, title: tr(c.name) })),
    choice({ href: link('atelier'), color: '#8fe0d6', picture: icon('brush', 120, '#8fe0d6'), title: t.workshop, text: t.workshopText }),
  )),
});

export const genres: PageMaker = ([id = '']) => {
  const category = findCategory(id);
  if (!category) return 'categories';
  return {
    back: 'categories',
    color: category.color,
    el: h('div', {}, heading(id === 'foot' ? t.chooseNation : t.chooseGenre), h('div', { class: 'choices grid' },
      ...category.genres.map((g) => petChoice({ href: link(`categories/${id}/${g.id}`), color: category.color, look: inGenre(id, g.id)[0]!.look, title: tr(g.name) })),
    )),
  };
};

export const genre: PageMaker = ([id = '', genreId = '']) => {
  const category = findCategory(id);
  const kind = category?.genres.find((g) => g.id === genreId);
  if (!category || !kind) return `categories/${category ? id : ''}`;
  return {
    back: `categories/${id}`,
    color: category.color,
    el: h('div', {}, h('p', { class: 'crumb' }, tr(kind.name)), heading(t.chooseCharacter), h('div', { class: 'choices three' }, ...inGenre(id, genreId).map((c) => characterCard(c, category.color)))),
  };
};
