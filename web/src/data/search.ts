import { CATEGORIES, CHARACTERS, type Character, slug } from './characters';

interface Entry {
  character: Character;
  words: string[];
  name: string;
}

const INDEX: Entry[] = CHARACTERS.map((character) => {
  const category = CATEGORIES.find((c) => c.id === character.category)!;
  const genre = category.genres.find((g) => g.id === character.genre)!;
  const text = [character.name, character.role.fr, character.role.en, genre.name.fr, genre.name.en, category.name.fr, category.name.en];
  return { character, name: slug(character.name), words: text.flatMap((t) => slug(t).split('-')) };
});

/** Nombre de lettres à changer pour passer de a à b, abandonné au-delà de `max`. */
function distance(a: string, b: string, max: number): number {
  if (Math.abs(a.length - b.length) > max) return max + 1;
  let row = Array.from({ length: b.length + 1 }, (_, i) => i);
  for (let i = 1; i <= a.length; i++) {
    const next = [i];
    for (let j = 1; j <= b.length; j++)
      next[j] = Math.min(next[j - 1]! + 1, row[j]! + 1, row[j - 1]! + (a[i - 1] === b[j - 1] ? 0 : 1));
    row = next;
  }
  return row[b.length]!;
}

/** Note d'un mot cherché : 0 = parfait, null = ne correspond pas. */
function score(term: string, entry: Entry): number | null {
  if (entry.name.startsWith(term)) return 0;
  if (entry.words.includes(term)) return 1;
  if (entry.words.some((w) => w.startsWith(term))) return 2;
  if (term.length >= 3 && entry.words.some((w) => w.includes(term))) return 3;
  // Une faute de frappe, deux pour les mots longs
  const max = term.length >= 7 ? 2 : term.length >= 4 ? 1 : 0;
  if (max && entry.words.some((w) => distance(term, w, max) <= max)) return 4;
  return null;
}

export function search(query: string): Character[] {
  const terms = slug(query).split('-').filter(Boolean);
  if (!terms.length) return [];
  return INDEX.flatMap((entry) => {
    const scores = terms.map((term) => score(term, entry));
    return scores.includes(null) ? [] : [{ entry, total: scores.reduce<number>((a, b) => a + b!, 0) }];
  })
    .sort((a, b) => a.total - b.total)
    .map(({ entry }) => entry.character);
}
